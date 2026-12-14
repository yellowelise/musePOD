"""Read-only, paged access to the paired Muse's two chat views."""
import uuid
from urllib.parse import urlencode

PAGE = 20


def pod_session(service):
    return str(uuid.uuid5(uuid.NAMESPACE_URL, 'musepod:'+service.identity.node_id))


def visible_message(row, sid):
    payload = row.get('payload')
    if not isinstance(payload, dict) or row.get('visibility') != 'public':
        return None
    if row.get('role') not in ('user', 'assistant'):
        return None
    if sid:
        if payload.get('session_id') != sid: return None
    elif payload.get('is_thread') is not False:
        return None
    # Never substitute internal task metadata or raw model output for display text.
    text = row.get('display_text')
    if row.get('display_text_ready') is False:
        text = 'Messaggio in elaborazione…'
    elif not isinstance(text, str) or not text.strip():
        text = 'Allegato' if row.get('resources') else 'Messaggio senza testo'
    at = row.get('occurred_at_ms')
    return dict(seq=row['seq'], role=row['role'], text=text,
                at=at if type(at) is int and 0 < at < 8640000000000000 else None)


async def read_history(service, options):
    if not isinstance(options,dict) or options.get('chat') not in ('pod','main'):
        raise ValueError('Invalid chat')
    before = options.get('before')
    if before is not None and (type(before) is not int or not 0 < before <= 2**53-1):
        raise ValueError('Invalid cursor')
    link = service._routable() if service else None
    if not link: return dict(error='Muse non è connesso.')
    sid = pod_session(service) if options['chat']=='pod' else None
    params = {}
    if sid: params['session_id'] = sid
    if before: params['before_seq'] = before
    # Buffered Link replies have a 1 MiB limit. Reduce the page on large messages.
    for limit in (PAGE, 5, 1):
        path = '/chat/history?' + urlencode(dict(limit=limit, **params))
        try:
            reply = await link.request('GET', path, headers=link._http_headers(), timeout=12)
            break
        except ValueError as exc:
            if str(exc) != 'response too large' or limit == 1: raise
    if service._routable() is not link:
        return dict(error='La connessione è cambiata. Riapri la cronologia.')
    if reply['status'] == 403:
        return dict(error='Muse non consente a questo dispositivo di leggere la cronologia.')
    if reply['status'] == 404 and sid:
        return dict(messages=[], before=None)
    body = reply['response']
    if not reply['ok'] or not isinstance(body,dict) or body.get('ok') is not True:
        return dict(error='Cronologia non disponibile. Riprova tra poco.')
    result = body['result']
    rows = result['chat_events']
    if not isinstance(rows,list): raise ValueError('Invalid history')
    messages = {}
    cursor = None
    for row in rows:
        seq = row.get('seq')
        if type(seq) is not int or not 0 < seq <= 2**53-1 or (before and seq >= before):
            continue
        cursor = min(seq,cursor) if cursor else seq
        if message := visible_message(row,sid):
            messages[seq] = message
    return dict(messages=[messages[k] for k in sorted(messages)],
                before=cursor if result.get('has_more') else None)
