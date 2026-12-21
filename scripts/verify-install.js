// Added to the generated flasher. Leave the install button disabled on any mismatch.
async function verifyParts(data, manifestPath) {
  const builds = data.builds
  const offsets = [0, 65536, 118784, 131072]
  if (builds.length !== 1 || builds[0].chipFamily !== 'ESP32-S3' ||
      data.new_install_prompt_erase !== true || builds[0].parts.length !== offsets.length) throw Error('Layout')
  for (const [i, part] of builds[0].parts.entries()) {
    if (part.offset !== offsets[i] || !/^[0-9a-f]{16}-[a-zA-Z0-9_-]+\.bin$/.test(part.path)) throw Error('Part')
    const response = await fetch(new URL(part.path, new URL(manifestPath, location.href)), {signal:AbortSignal.timeout(20000)})
    if (!response.ok) throw Error('Read')
    const digest = await crypto.subtle.digest('SHA-256', await response.arrayBuffer())
    const hash = Array.from(new Uint8Array(digest), b=>b.toString(16).padStart(2,'0')).join('')
    if (part.sha256 !== hash || !part.path.startsWith(hash.slice(0,16))) throw Error('Checksum')
  }
  return data
}
