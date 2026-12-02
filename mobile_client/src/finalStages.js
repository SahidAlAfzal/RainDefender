// World coordinates and simulation units follow PassTerrain.h and SiegeTerrain.h.
const clamp=(v,min,max)=>Math.max(min,Math.min(max,v));
const random=(a,b)=>a+Math.random()*(b-a);
const close=(x,target,r)=>Math.abs(x-target)<r;
const passPoints=[[0,613],[125,606],[400,606],[740,548],[965,562],[1230,634],[1500,574],[1740,537],[1880,555],[2250,474]];
const campRoof=[[72,502],[157,420],[260,502]];
const sheds=[980,1620],crates=[756,1280,1798],spots=[78,314,461];
const tent=x=>x>=94&&x<=243;
function passGround(x){
 for(let i=1;i<passPoints.length;i++){
  const [end,b]=passPoints[i],[start,a]=passPoints[i-1];
  if(x<=end){const u=clamp((x-start)/(end-start),0,1);return a+(b-a)*u*u*(3-2*u);}
 }
 return 474;
}
function siegeGround(x){
 if(x<=520)return 617;if(x<720)return 617-(x-520)*61/200;
 if(x<=1380)return 556;if(x<1580)return 556+(x-1380)*23/200;
 return x>=2120&&x<2320?665:579;
}
function crossing(x,y,X,Y,segments){
 for(let i=1;i<segments.length;i++){
  const [a,b]=segments[i-1],[e,f]=segments[i],dx=X-x,dy=Y-y,sx=e-a,sy=f-b,den=dx*sy-dy*sx;
  if(!den)continue;
  const t=((a-x)*sy-(b-y)*sx)/den,u=((a-x)*dy-(b-y)*dx)/den;
  if(t>=0&&t<=1&&u>=0&&u<=1)return [x+dx*t,y+dy*t];
 }
}
export class FrozenPass{
 width=2400;start=270;ground=passGround;fuel=100;warmth=100;cold=0;chop=0;target=null;remaining=95;
 roof=[[2,27],[12,21],[20,13],[31,0],[43,14],[55,25],[61,28]].map(([x,y])=>[150+x*2.25,462+y*2.25]);
 trees=[[1820,176],[1902,222],[1984,188],[2092,208],[2180,166]].map(([x,h])=>({x,h,cut:false}));
 constructor(){
  const pool=[520,648,790,916,1050,1190,1320,1452,1586,1720];
  this.logs=Array.from({length:4},()=>pool.splice(Math.floor(Math.random()*pool.length),1)[0]);
 }
 get radius(){return this.fuel>0?50+.85*this.fuel:0;}
 cover(...coords){return crossing(...coords,this.roof);}
 sheltered(g){return Math.hypot(g.x-300,g.y-606)<this.radius;}
 context(g){
  if(!g.grounded)return '';
  if(close(g.x,300,67)&&g.cargo&&this.fuel<100)return 'STOKE';
  if(g.cargo<3&&this.logs.some(x=>close(x,g.x,35)))return 'TAKE LOG';
  if(g.cargo<3&&this.trees.some(t=>!t.cut&&close(t.x,g.x,38.01)))return 'CHOP PINE';
  return '';
 }
 tick(g,dt,k){
  this.remaining=Math.max(0,95-g.t);
  if(this.remaining)this.fuel=Math.max(0,this.fuel-dt*100/30);
  const delta=this.sheltered(g)?22:this.remaining?-2.8*g.hazard:2.8;
  this.warmth=clamp(this.warmth+dt*delta,0,100);
  if(this.warmth===0){this.cold+=dt*6;const loss=Math.floor(this.cold);g.hp=Math.max(0,g.hp-loss);this.cold-=loss;}else this.cold=0;
  const action=k.use?this.context(g):'';
  if(action==='STOKE'&&!g.lastUse){
   const n=Math.min(g.cargo,Math.ceil((100-this.fuel)/35));g.cargo-=n;g.bank+=n;
   this.fuel=Math.min(100,this.fuel+n*35);g.burst(300,580,'#ffc577');g.sound("deposit");
  }else if(action==='TAKE LOG'){
   const i=this.logs.findIndex(x=>close(x,g.x,35));g.burst(this.logs[i],g.y-12,'#b8956a');this.logs.splice(i,1);g.cargo++;g.sound("pickup");
  }
  const tree=action==='CHOP PINE'&&Math.abs(g.v)<=25?this.trees.find(t=>!t.cut&&close(t.x,g.x,38.01)):null;
  if(tree!==this.target||!tree)this.chop=0;this.target=tree;
  if(tree){
   g.face=g.x<=tree.x?1:-1;const before=this.chop;this.chop+=dt;
   for(const hit of [.36,.87])if(before<hit&&this.chop>=hit){g.burst(tree.x,g.y-41,'#d4b989');g.sound("work");}
   if(this.chop>=1.1){tree.cut=true;for(let i=0;i<g.cargo;i++)this.logs.push(tree.x+(i?20:-20));g.cargo=3;g.sound("pickup");this.target=null;this.chop=0;}
  }
 }
}
export class Siege{
 width=2820;start=165;ground=siegeGround;durability=5;guard=false;progress=0;broken=0;
 tools=[true,true,true];cranking=false;interrupted=false;banner=0;shake=0;gate=0;
 strikeIn=9;warning=-1;bolt=0;targetX=0;arrows=[];
 towers=[[2345,364,3],[2465,291,5]].map(([x,y,next])=>({x,y,next,draw:0,release:0}));
 roofs=[campRoof,...sheds.map(x=>[[x-67,siegeGround(x)-141],[x+67,siegeGround(x)-123]])];
 cover(...coords){for(const roof of this.roofs){const hit=crossing(...coords,roof);if(hit)return hit;}}
 sheltered(g){return tent(g.x)||g.x>=2540;}
 context(g){
  if(!g.grounded)return '';
  const tool=spots.findIndex((x,i)=>this.tools[i]&&close(g.x,x,49));
  if(!g.cargo&&tool>=0)return tool===1?'WRENCH + REPAIR':'WRENCH';
  if(tent(g.x)||close(g.x,314,49))return 'REPAIR';
  if(close(g.x,2040,49)&&this.progress<100)return g.cargo?'CRANK':'NEED WRENCH';
  return '';
 }
 get shieldRaised(){return this.durability>0 && (this.guard||this.cranking);}
 damageShield(g,cost){
  this.durability=Math.max(0,this.durability-cost);g.burst(g.x+14*g.face,g.y-51,'#fff2c7');
  g.sound(this.durability?"shield_block":"shield_break");if(!this.durability){this.guard=false;g.burst(g.x,g.y-46,'#af7950');}
 }
 tick(g,dt,k){
  this.shake=Math.max(0,this.shake-dt);this.banner=Math.max(0,this.banner-dt);this.bolt=Math.max(0,this.bolt-dt);
  if(!k.use)this.interrupted=false;
  if(k.use&&!g.lastUse&&g.grounded){
   if(tent(g.x)||close(g.x,314,49)){this.durability=5;g.sound("work");g.burst(g.x,g.y-55,'#ffdb94');}
   const i=spots.findIndex((x,i)=>this.tools[i]&&close(x,g.x,49));
   if(!g.cargo&&i>=0){this.tools[i]=false;g.cargo=1;g.sound("pickup");}
  }
  this.cranking=k.use&&!this.interrupted&&this.context(g)==='CRANK';
  if(this.progress<100){this.lightning(g,dt);this.archers(g,dt);}
  if(this.cranking&&g.hp>0){
   if(g.t>=(this.workAt??0)){g.sound("work");this.workAt=g.t+.5;}
   const limit=[33,66,100][this.broken];this.progress=Math.min(limit,this.progress+10*dt);
   if(this.progress===limit){g.cargo=0;g.bank++;this.cranking=false;this.shake=.34;g.burst(2040,530,'#fffbd2');
    if(limit<100){this.broken++;this.banner=4;g.sound("wrench-snap");}else{this.arrows=[];this.warning=-1;g.sound("bridge-lock");}
   }
  }
  if(this.progress===100)this.gate=Math.min(1,this.gate+dt*.8);
 }
 lightning(g,dt){
  if(this.warning<0){
   this.strikeIn-=dt*g.hazard;if(this.strikeIn<=0&&!this.sheltered(g)){this.targetX=clamp(g.x+random(-28,28),310,2090);this.warning=0;}
   return;
  }
  this.warning+=dt;if(this.warning+1e-9<4)return;
  this.warning=-1;this.bolt=.23;this.shake=.24;this.strikeIn=random(7,11);g.burst(this.targetX,this.ground(this.targetX),'#fff2aa');
  if(!this.sheltered(g)&&close(g.x,this.targetX,62.01)){
   g.hp=Math.max(0,g.hp-Math.round((this.guard?15:38)*g.hazard));if(this.guard)this.damageShield(g,2);
  }
 }
 archers(g,dt){
  for(const t of this.towers){
   t.release=Math.max(0,t.release-dt);t.next-=dt*g.hazard;if(t.next>0)continue;
   t.draw+=dt;if(t.draw<.72)continue;t.draw=0;t.release=.24;
   const dx=g.x-t.x,dist=Math.abs(dx),flight=Math.max(.3,dist/(610*g.hazard)),vx=dx/flight,vy=(g.y-44-t.y)/flight-62.5*flight;
   const spread=dist>1000?18:dist>500?10:2.5,angle=random(-spread,spread)*Math.PI/180;
   this.arrows.push({x:t.x,y:t.y,vx:vx*Math.cos(angle)-vy*Math.sin(angle),vy:vx*Math.sin(angle)+vy*Math.cos(angle),damage:dist>1000?10:dist>500?15:24});
   t.next=dist>1000?random(6,10):dist>500?random(2,3):random(.85,1.55);
  }
  this.arrows=this.arrows.filter(a=>{
   const x=a.x,y=a.y;a.vy+=125*dt;a.x+=a.vx*dt;a.y+=a.vy*dt;
   if(this.cover(x,y,a.x,a.y)||a.x<0||a.x>2820||a.y>this.ground(a.x))return false;
   if(crates.some(cx=>close(a.x,cx,24)&&a.y>=this.ground(cx)-38))return false;
   if(close(g.x,a.x,22)&&a.y>=g.y-84&&a.y<=g.y){
    if(this.shieldRaised)this.damageShield(g,1);
    else if(g.ward&&!this.cranking)g.ward--;
    else{g.hp=Math.max(0,g.hp-Math.round(a.damage*g.hazard));if(this.cranking){this.cranking=false;this.interrupted=true;}}
    return false;
   }return true;
  });
 }
}
export {spots,sheds,crates};
