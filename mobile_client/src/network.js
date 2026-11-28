import {score} from './save.js';
export class Community {
 constructor(profile,changed){this.p=profile;this.changed=changed;this.entries=[];this.messages=[];this.online=false;this.count=0;this.generation=0;this.seq=0;}
 close(){this.generation++;this.socket?.close();this.socket=null;this.online=false;this.count=0;}
 async request(path,body){
  const url=this.p.url.replace(/\/+$/,'');if(!/^https?:\/\//i.test(url))throw Error('Offline');
  const controller=new AbortController(),timer=setTimeout(()=>controller.abort(),3500);
  try{const r=await fetch(url+path,{signal:controller.signal,...(body?{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(body)}:{})});if(!r.ok)throw Error(r.status);return await r.json();}finally{clearTimeout(timer);}
 }
 async board(){const seq=++this.seq,gen=this.generation;try{const data=await this.request('/api/leaderboard');if(gen===this.generation&&seq===this.seq){this.entries=data.entries;this.changed();}}catch{}}
 async sync(){try{await this.request('/api/score',score(this.p));await this.board();}catch{/* Local records are submitted again on refresh. */}}
 connect(){
  this.close();this.entries=[];this.messages=[];this.changed();const gen=this.generation;
  if(!this.p.url)return;
  let ws;try{const u=new URL(this.p.url.replace(/\/+$/,'')+'/ws/chat');u.protocol=u.protocol==='https:'?'wss:':'ws:';u.search=new URLSearchParams({player:this.p.name,platform:'MOB'});ws=this.socket=new WebSocket(u);}catch{return;}
  const timeout=setTimeout(()=>{if(ws.readyState===0)ws.close();},4000);
  const merge=rows=>{const byId=new Map(this.messages.map(m=>[m.id,m]));for(const m of rows)byId.set(m.id,m);this.messages=[...byId.values()].sort((a,b)=>a.id-b.id).slice(-150);this.changed();};
  ws.onopen=async()=>{if(gen!==this.generation)return;clearTimeout(timeout);this.online=true;this.changed();this.sync();
   try{const {messages}=await this.request('/api/chat/history');if(gen===this.generation)merge(messages);}catch{}};
  ws.onmessage=e=>{if(gen!==this.generation)return;const m=JSON.parse(e.data);if(m.type==='presence'){this.count=m.online;this.changed();}else if(m.type==='chat')merge([m]);else if(m.type==='leaderboard_update')this.board();};
  ws.onclose=()=>{clearTimeout(timeout);if(gen===this.generation){this.online=false;this.count=0;this.changed();}};
 }
 send(text){text=text.trim();if(text&&[...text].length<=200&&this.socket?.readyState===1){this.socket.send(JSON.stringify({type:'chat',text}));return true;}return false;}
}
