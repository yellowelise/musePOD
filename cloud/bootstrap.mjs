import {createHash,randomBytes} from 'node:crypto'
import {writeFileSync,mkdirSync} from 'node:fs'
import {join} from 'node:path'
import {password} from './server.mjs'
// Run once on a trusted workstation. Use an empty, private directory outside the repository.
const [, ,dir,origin]=process.argv
if(!dir||(origin!=='http://localhost:8766' && new URL(origin).protocol!=='https:')||new URL(origin).origin!==origin)throw Error('Use a private directory and HTTPS origin')
mkdirSync(dir,{mode:0o700,recursive:true})
const secret=n=>randomBytes(n).toString('base64url')
const token=secret(32),pass=secret(21),mac='02'+randomBytes(5).toString('hex').toUpperCase()
const cfg={origin,master:secret(32),mac,password:await password(pass),tokenHash:createHash('sha256').update(token).digest('hex')}
const save=(name,data)=>writeFileSync(join(dir,name),data,{flag:'wx',mode:0o600})
save('config.secret',Buffer.from(JSON.stringify(cfg)).toString('base64url'))
save('device.secret',JSON.stringify({origin,mac,token}))
save('accesso.txt',[origin,'Superadmin','MAC  '+mac.match(/../g).join(':'),'Password iniziale  '+pass,'','Per il codice apri 2FA sul POD virtuale locale.','Cambia la password dalla scheda Dispositivi e conserva le credenziali in un gestore sicuro.'].join('\r\n'))
