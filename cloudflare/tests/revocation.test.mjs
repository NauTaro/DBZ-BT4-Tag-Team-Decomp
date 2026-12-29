import test from 'node:test';
import assert from 'node:assert/strict';
import {DatabaseSync} from 'node:sqlite';
import {OnlineCore} from '../online_core.mjs';
import worker,{OnlineCoordinator} from '../online_worker.mjs';
import {createSession,sha256,verifyAccess} from '../online_auth.mjs';
function fixture(){
 const db=new DatabaseSync(':memory:');let now=Date.now();
 const sql={exec(q,...a){if(!a.length&&!/^(SELECT|PRAGMA table_info)/i.test(q)){db.exec(q);return [];}return db.prepare(q).all(...a);}};
 const core=new OnlineCore(sql,()=>now),secret='admission-test-only-'.repeat(3);
 core.run("INSERT INTO online_meta VALUES('admission','open')");
 const coordinator=Object.assign(Object.create(OnlineCoordinator.prototype),{core,env:{AUTH_SECRET:secret},authTail:Promise.resolve()});
 async function user(){const id=crypto.randomUUID();core.run('INSERT INTO online_users VALUES(?,?)',id,now);return createSession(core,id,secret);}
 return {core,coordinator,secret,user,tick:n=>now+=n};
}
function setup(){
 const f=fixture(),w=f.coordinator,sockets=[];
 w.env.ADMIN_SECRET=crypto.randomUUID();
 w.ctx={storage:{transactionSync(fn){f.core.sql.exec('BEGIN');try{const r=fn();f.core.sql.exec('COMMIT');return r;}catch(e){f.core.sql.exec('ROLLBACK');throw e;}}},
   getWebSockets:()=>sockets};
 function post(path,data,token){
   return w.fetch(new Request('https://example.com/v5/'+path,{method:'POST',body:JSON.stringify(data),
     headers:{Authorization:'Bearer '+token}})).then(r=>r.json());
 }
 const admin=(data)=>post('admin/online-ban',data,w.env.ADMIN_SECRET);
 async function ws(s){
   const x={sent:[],serializeAttachment(v){this.a=v},deserializeAttachment(){return this.a},close(code){this.closed=code},send(v){this.sent.push(JSON.parse(v))}};
   sockets.push(x);await w.webSocketMessage(x,JSON.stringify({op:'authenticate',access_token:s.access_token}));return x;
 }
 return {...f,w,ws,admin,post};
}
test('permanent ban revokes all sessions for one identity only, including after manual reversal',async()=>{
 const {core,user,secret,admin,ws,post}=setup();
 const a=await user(),id=a.user.id,a2=await createSession(core,id,secret),b=await user();
 const sockets=await Promise.all([a,a2,b].map(ws));
 assert.ok(sockets.every(x=>x.sent.length===1));
 core.run('INSERT INTO online_turn VALUES(?,?,?,?)',id,'one','{}',Date.now()+100000);
 const api=s=>post('api',{op:'nickname_get',args:{}},s.access_token);
 assert.equal((await admin({state:'banned',user:id,reason:'test'})).state,'banned');
 assert.deepEqual(sockets.map(x=>x.closed),[1008,1008,undefined]);
 assert.equal(core.one('SELECT count(*) n FROM online_turn WHERE user_id=?',id).n,0);
 assert.equal(core.one('SELECT count(*) n FROM online_sessions WHERE user_id=?',id).n,0);
 assert.equal((await ws(a)).closed,1008);
 await assert.rejects(()=>createSession(core,id,secret),/ACCOUNT_BANNED/);
 for(const s of [a,a2]){
   assert.equal((await api(s)).error,'AUTH_REQUIRED');
   assert.equal((await post('auth/refresh',{refresh_token:s.refresh_token})).error,'AUTH_REQUIRED');
 }
 assert.equal((await api(b)).error,undefined);
 await admin({state:'unbanned',user:id});
 assert.equal((await api(a)).error,'AUTH_REQUIRED');
 assert.equal((await ws(a2)).closed,1008);
 const fresh=await createSession(core,id,secret);
 assert.equal((await api(fresh)).error,undefined);
});
test('revocation during issue or refresh invalidates pending work',async()=>{
 for(const refresh of [true,false]){
  const {core,user,secret}=setup(),s=await user(),id=s.user.id;
  const hash=await sha256(s.refresh_token);
  const pending=refresh?createSession(core,id,secret,hash,s.refresh_token):createSession(core,id,secret);
  core.setBan({user:id,reason:'test'});
  await assert.rejects(pending,/AUTH_REQUIRED|ACCOUNT_BANNED/);
  assert.equal(core.one('SELECT count(*) n FROM online_sessions').n,0);
 }
});
test('competitive approval is account-bound and never overrides a ban',async()=>{
 const {w,user,post,admin}=setup(),s=await user(),other=await user(),id=s.user.id;
 w.env.FAIRPLAY_RESTRICT_RANKED='1';
 const queue=x=>post('api',{op:'ranked_queue',args:{approved:true,user:id}},x.access_token);
 const allow=(secret)=>post('admin/competitive-access',{user:id,enabled:true},secret);
 assert.equal((await queue(s)).error,'RANKED_APPROVAL_REQUIRED');
 assert.equal((await allow(s.access_token)).error,'AUTH_REQUIRED');
 assert.equal((await allow(w.env.ADMIN_SECRET)).enabled,true);
 assert.notEqual((await queue(s)).error,'RANKED_APPROVAL_REQUIRED');
 assert.equal((await queue(other)).error,'RANKED_APPROVAL_REQUIRED');
 await admin({state:'banned',user:id,reason:'test'});
 assert.equal((await allow(w.env.ADMIN_SECRET)).error,'ACCOUNT_BANNED');
 assert.equal((await queue(s)).error,'AUTH_REQUIRED');
});
test('websocket respects original expiry, previous attachment and admin timing',async()=>{
 const {w,user,ws,core}=setup(),s=await user(),socket=await ws(s);
 assert.equal(socket.a.expires,JSON.parse(Buffer.from(s.access_token.split('.')[1],'base64url')).exp*1000);
 socket.a.expires=Date.now()-1;
 await w.webSocketMessage(socket,JSON.stringify({op:'nickname_get',consumer:0,serial:1}));
 assert.equal(socket.closed,1008);
 const other=await ws(s);delete other.a.epoch;
 core.setBan({user:s.user.id,reason:'test'});
 await w.webSocketMessage(other,JSON.stringify({op:'nickname_get',consumer:0,serial:2}));
 assert.equal(other.closed,1008);
});
test('password owner gets the reason, invalid credentials do not disclose sanctions',async()=>{
 const {post,user,admin}=setup(),s=await user();
 const body={name:'ReviewTest',password:'fixture-private-12345'};
 const register=await post('auth/password',{...body,action:'register'},s.access_token);
 assert.ok(register.access_token);
 const reason='Sistema de combate automatizado detectado en tu instalación';
 await admin({state:'banned',user:s.user.id,reason});
 const wrong=await post('auth/password',{...body,action:'login',password:'other-password'});
 assert.equal(wrong.reason,undefined);
 assert.deepEqual(await post('auth/password',{...body,action:'login'}),{error:'ACCOUNT_BANNED',reason});
});
test('temporary sanction expiry needs a fresh sign-in and leaves a different account intact',async()=>{
 const {core,user,secret,admin,tick,post}=setup(),s=await user(),other=await user();
 await admin({state:'banned',user:s.user.id,reason:'test',expires:core.now()+1000});
 tick(1100);
 assert.equal(core.banReason(s.user.id),null);
 assert.equal((await post('api',{op:'nickname_get'},s.access_token)).error,'AUTH_REQUIRED');
 assert.equal((await post('api',{op:'nickname_get'},other.access_token)).error,undefined);
 assert.ok((await createSession(core,s.user.id,secret)).access_token);
});
test('emergency mode requires individual admission after an explicit new registration',async()=>{
 const {w,post,user,admin}=setup(),original=await user();
 w.env.FAIRPLAY_RESTRICT_ONLINE='1';
 await admin({state:'banned',user:original.user.id,reason:'test'});
 const guest=await post('auth/start',{});
 assert.notEqual(guest.user.id,original.user.id);
 for(const op of ['join','create','queue','ranked_queue']){
   const result=await post('api',{op,args:{}},guest.access_token);
   assert.match(result.error,/^(RANKED|ACCOUNT)_APPROVAL_REQUIRED$/);
 }
 assert.equal((await post('api',{op:'nickname_get'},guest.access_token)).error,undefined);
});
