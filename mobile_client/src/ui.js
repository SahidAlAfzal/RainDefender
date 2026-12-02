import {catalog,categories,price,titles} from './catalog.js';
import {fresh,owns,score,store} from './save.js';
import {Community} from './network.js';
const root=document.querySelector('#ui');
function el(tag,cls='',text=''){const e=document.createElement(tag);e.className=cls;e.textContent=text;if(typeof text==='string'&&/coins?\b/.test(text))e.classList.add('coinLabel');return e;}
function button(label,fn,cls='',disabled=false){const b=el('button',cls,label);b.disabled=disabled;b.onclick=fn;return b;}
function field(value,max=200){const i=el('input');i.value=value;i.maxLength=max;return i;}
import {pet,lines,travel} from "./polish.js";
export class UI{
 constructor(a,p,start,resume,abandon){
  Object.assign(this,{a,p,start,resume,abandon,cat:0,idx:0,tab:0,run:false});this.net=new Community(p,()=>this.updateCommunity());this.home();
 }
 shell(page,title){
  this.page=page;root.hidden=false;root.replaceChildren();const bar=el('header','bar'),logo=el('img');logo.src='./icon-192.png';logo.alt='';
  bar.append(logo,el('span','',this.p.name),el('b','',this.p.coins+' coins   ·   '+score(this.p).total_stars+' / 12 ★'));root.append(bar);
  const box=el('section','panel page');if(title){const h=el('div','head');h.append(el('h2','',title),button('Menu',()=>this.home(),'small'));box.append(h);root.append(box);}return box;
 }
 home(){this.abandon();const b=this.shell('home'),split=el('div','split'),hero=el('div','hero');hero.append(el('p','','The Broken Seasons'),el('h1','','Rain Defender'),el('small','','Endless best   '+this.p.endlessBest+' pts'));b.className='panel buttons';for(const [s,fn] of [['Story Mode',()=>this.chapters()],['Endless Mode',()=>this.play(0,'endless')],['Wardrobe & Shop',()=>this.wardrobe()],['Community',()=>this.community(true)],['Settings',()=>this.settings()]])b.append(button(s,fn,s==='Story Mode'?'primary':''));split.append(hero,b);root.append(split);}
 chapters(){const b=this.shell('chapters','Chapter Select'),grid=el('div','grid');const selector=el('div','tabs');for(const d of ['Easy','Medium','Hard'])selector.append(button(d,()=>{this.p.difficulty=d;store(this.p);this.chapters();},this.p.difficulty===d?'on':''));b.append(selector);titles.forEach((t,i)=>{const r=this.p.records[i];
  const btn=button((i+1)+'. '+t,()=>{this.runStats=[];this.story(i);},'card');btn.append(el('small','','★'.repeat(r.stars)+'☆'.repeat(3-r.stars)+'   ·   Best '+r.score+'   ·   '+(r.time?r.time.toFixed(1)+'s':'Open')));grid.append(btn);});b.append(grid);}
 story(i){this.storyChapter=i;const b=this.shell('story',titles[i]+' · '+this.p.difficulty);b.append(el('p','muted',i===3?'The cyclone has cut off the fortress. Collect wrenches at camp, brace your shield against arrows, and lower the drawbridge.':i===2?'Your balloon is grounded below the fortress. Feed the bonfire and protect your warmth for 95 seconds. When the storm clears, walk east.':i===1?'Cross the flooded road and mine ore under the quarry roof. Forge twelve ores at camp, then board the balloon.':'Take wheat at the tent. Load twelve bundles into the boat, then walk to its bow.'),button('Begin chapter',()=>this.play(i,'story'),'primary'));}
 play(i,mode){this.page='game';root.hidden=true;this.start(i,mode);}
 pause(){const b=this.shell('pause','Paused');b.append(button('Resume',()=>{this.page='game';root.hidden=true;this.resume();},'primary'));}
 result(g,won,r){const b=this.shell('result',won?'Chapter clear · '+this.p.difficulty:g.mode==='endless'?'Endless Downpour':'Lost to the storm');if(won)b.append(el('h2','status sparkle','★'.repeat(r.stars)+'☆'.repeat(3-r.stars)));b.append(el('h3','',r.points+' points   ·   +'+r.coins+' coins'),el('p','muted',g.t.toFixed(1)+'s   ·   '+g.dodged+' drops dodged   ·   '+g.bank+' banked'));const row=el('div','row');if(won){
   this.runStats??=[];this.runStats[g.chapter]={time:g.t,dodged:g.dodged,bank:g.bank,points:r.points,stars:r.stars};
   if(g.chapter<3)row.append(button('Next chapter',()=>this.beginTravel(g),'primary'));
   else row.append(button('Victory',()=>this.victory(),'primary'));
  }row.append(button('Replay',()=>this.play(g.chapter,g.mode)),button('Chapter select',()=>this.chapters()));b.append(row);this.net.sync();}
 dialogue(g,i,done){
  this.page='dialogue';root.hidden=false;root.replaceChildren();
  const box=el('section','parchment'),portrait=el('canvas');portrait.width=80;portrait.height=80;
  const c=portrait.getContext('2d');c.imageSmoothingEnabled=false;c.drawImage(g.sprite[0][0],25,8,32,32,0,0,80,80);
  const body=el('div'),line=el('p');body.append(el('h2','',this.p.name),line);
  let n=0,age=0;this.reveal=dt=>{age+=dt;line.textContent=lines[i][n].slice(0,Math.floor(age*48));c.drawImage(this.a.sheets['GandalfHardcore Emoji'][i][Math.floor(age*7)%19],56,56,24,24);};
  box.onclick=()=>{if(age*48<lines[i][n].length)age=10;else if(n===0){n++;age=0;}else done();};
  const skip=button('Skip',e=>{e.stopPropagation();done();});box.append(portrait,body,skip);root.append(box);this.reveal(0);
 }
 beginTravel(g){
  this.page='travel';root.replaceChildren();root.hidden=false;let age=0;
  const end=()=>this.story(g.chapter+1);const skip=button('Skip →',end,'skipTravel');root.append(skip);
  this.travelFrame=(c,dt)=>{age+=dt;travel(c,g,age);if(age>=6)end();};
 }
 victory(){
  const b=this.shell('victory','The seasons return'),totals={time:0,dodged:0,bank:0,points:0,stars:0};
  for(const stage of this.runStats.filter(Boolean))for(const k of Object.keys(totals))totals[k]+=stage[k];
  b.append(el('h3','status','Sanctuary Fortress · Victory'),
   el('p','muted',Math.floor(totals.time/60)+'m '+Math.floor(totals.time%60)+'s   ·   '+totals.dodged+' drops dodged   ·   '+totals.bank+' items banked'),
   el('p','',totals.points+' points   ·   '+totals.stars+' stars this run'),
   button('Leaderboard',()=>{this.tab=0;this.community(true);},'primary'));
 }
 wardrobe(){
  const b=this.shell('wardrobe','Wardrobe & Shop'),wrap=el('div','ward'),left=el('div','stack'),right=el('div'),tabs=el('div','tabs'),tiles=el('div','tiles');
  this.preview=el('canvas','preview');this.preview.width=160;this.preview.height=128;
  let outfit=[...this.p.outfit];if(this.cat<5)outfit[this.cat]=catalog[this.cat][this.idx];this.frames=this.a.composite(outfit,this.cat===6?catalog[6][this.idx]:this.p.equippedHat);
  left.append(this.preview,button(this.run?'Preview · Run':'Preview · Idle',()=>{this.run=!this.run;this.wardrobe();}));
  categories.forEach((n,c)=>tabs.append(button(n,()=>{this.cat=c;this.idx=c<5?catalog[c].indexOf(this.p.outfit[c]):0;this.wardrobe();},c===this.cat?'on':'')));
  const c=this.cat,i=this.idx;const equipped=c===6?this.p.equippedHat:c===7?this.p.equippedCompanion:this.p.outfit[c];const first=Math.floor(i/6)*6;catalog[c].forEach((n,j)=>j>=first&&j<first+6&&tiles.append(button(n+' · '+(equipped===n?'Equipped':owns(this.p,c,j)?'Owned':price(c,j)+' coins'),()=>{this.idx=j;this.wardrobe();},i===j?'on':'')));
  const owned=owns(this.p,c,i),id=catalog[c][i],cost=price(c,i);
  right.append(tabs,tiles);if(catalog[c].length>6){const nav=el('div','tabs');nav.append(button('Previous',()=>{this.idx=first-6;this.wardrobe();},'',first===0),button('Next',()=>{this.idx=first+6;this.wardrobe();},'',first+6>=catalog[c].length));right.append(nav);}if(c===5)right.append(el('p','muted',i?'Dash recharges 10% faster.':'Start with 115 maximum HP.'));
  right.append(button(owned?(c===5?'Owned':equipped===id?'Equipped':'Equip'):this.p.coins<cost?'Need '+(cost-this.p.coins)+' more coins':'Buy · '+cost+' coins',()=>{
   if(!owned){if(this.p.coins<cost)return;this.p.coins-=cost;this.p.owned.push(id);this.sound("coin");this.purchaseTime=performance.now()/1000;}if(c===6)this.p.equippedHat=id;if(c===7)this.p.equippedCompanion=id;if(c<5)this.p.outfit[c]=id;store(this.p);this.wardrobe();
  },'primary',owned?(c===5||equipped===id):this.p.coins<cost));wrap.append(left,right);b.append(wrap);
 }
 animate(t){if(this.page!=='wardrobe')return;const c=this.preview.getContext('2d'),row=this.frames[this.run?2:0],frame=row[Math.floor(t*(this.run?11:5))%row.length];c.clearRect(0,0,160,128);c.imageSmoothingEnabled=false;c.drawImage(frame,0,125-frame.feet*2,160,128);pet(c,this.a,this.cat===7?catalog[7][this.idx]:this.p.equippedCompanion,31,125,this.run,1,t);
 const age=t-this.purchaseTime;if(age>=0&&age<.5)c.drawImage(this.a.sheets['Character effects stars white'][0][Math.floor(age*10)],0,0,160,128);}
 settings(){
  const b=this.shell('settings','Settings'),grid=el('div','fields'),name=field(this.p.name,24),url=field(this.p.url,256),note=el('p','status');
  for(const [s,input] of [['Player name',name],['Community server URL',url]]){const l=el('label','',s);l.append(input);grid.append(l);}b.append(grid);
  const row=el('div','tiles'),soundLabel=()=>this.p.audio?'Game audio · On':'Game audio · Off';
  const toggle=button(soundLabel(),()=>{this.p.audio=!this.p.audio;store(this.p);toggle.textContent=soundLabel();});row.append(toggle);b.append(row);
  const save=button('Save settings',()=>{let u=url.value.trim();if(u){try{const parsed=new URL(u);if(!['http:','https:'].includes(parsed.protocol))throw Error();u=parsed.href.replace(/\/+$/,'');}catch{note.textContent='Enter an HTTP or HTTPS server URL.';return;}}
   if(!name.value.trim()){note.textContent='Enter a player name.';return;}this.net.close();this.p.name=name.value.trim();this.p.url=u;store(this.p);this.settings();},'primary');
  let armed=false;const reset=button('Reset save',()=>{if(!armed){armed=true;reset.textContent='Confirm erase';return;}this.net.close();Object.assign(this.p,fresh());store(this.p);this.cat=this.idx=0;this.home();});
  const actions=el('div','row');actions.append(save,reset,button('Community',()=>this.community(true)));b.append(actions,note);
 }
 community(connect=false){
  const b=this.shell('community','Community'),row=el('div','tabs');this.status=el('span','status');
  row.append(button('Leaderboard',()=>{this.tab=0;this.community();},this.tab?'':'on'),button('Live chat',()=>{this.tab=1;this.community();},this.tab?'on':''),button('Refresh',()=>this.net.online?this.net.sync():this.net.connect()),button('Settings',()=>this.settings()),this.status);b.append(row);
  this.list=el('div','scroll'+(this.tab?' feed':''));b.append(this.list);
  if(this.tab){const input=field('',200);input.placeholder='Message global chat';input.setAttribute('aria-label','Chat message');const send=()=>{if(this.net.send(input.value))input.value='';};const f=el('form','chatinput');f.onsubmit=e=>{e.preventDefault();send();};const submit=el('button','','Send');f.append(input,submit);b.append(f);
   const pills=el('div','tiles');for(const s of ['GG!','Check the leaderboard!','Storm incoming!','On mobile!'])pills.append(button(s,()=>this.net.send(s)));b.append(pills);}
  this.updateCommunity();if(connect)this.net.connect();
 }
 updateCommunity(){if(this.page!=='community'||!this.list)return;this.status.textContent=this.net.online?'Online • '+this.net.count+' active':this.p.url?'Offline mode':'Offline · Set server URL in Settings';this.list.replaceChildren();
  if(this.tab){for(const m of this.net.messages)this.list.append(el('p','',new Date(m.timestamp).toLocaleTimeString([], {hour:'2-digit',minute:'2-digit'})+'  ['+m.platform+'] '+m.sender+'   '+m.text));if(!this.net.messages.length)this.list.append(el('p','muted',this.net.online?'No messages yet.':'Connect to a server to chat.'));this.list.scrollTop=this.list.scrollHeight;}
  else{const table=el('table'),head=el('tr');for(const n of ['Rank','Player','Platform','Stars','Points'])head.append(el('th','',n));table.append(head);
   const s=score(this.p),rows=this.net.online?this.net.entries:[{...s,rank:1,total_points:s.story_score+s.endless_best+s.total_stars*500}];
   for(const r of rows){const tr=el('tr',r.platform==='MOB'&&r.player_name===this.p.name?'mine':'');for(const v of [r.rank,r.player_name,'['+r.platform+']',r.total_stars+'/12',r.total_points])tr.append(el('td','',String(v)));table.append(tr);}this.list.append(table);}
 }
}
