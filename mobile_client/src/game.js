import {FrozenPass,Siege} from './finalStages.js';
import {winterWorld,siegeWorld,stageAction} from './finalArt.js';
import {surface} from './assets.js';
const clamp=(v,a,b)=>Math.min(b,Math.max(a,v)),ease=t=>t*t*(3-2*t);
const knots=[[560,622],[790,564],[885,570],[1024,612],[1176,650],[1344,612],[1540,560],[1700,578],[1980,526]];
const forgePotionSpots=[794,980,1258,1680,1800];
const piers=[[1090,572,68],[1224,558,72]],veins=[2098,2208,2299];
function ground(x,forge){if(!forge||x<=560)return 622;for(let i=1;i<knots.length;i++){const [b,y]=knots[i],[a,z]=knots[i-1];if(x<=b)return z+(y-z)*ease((x-a)/(b-a));}return 526;}
function wind(t){return (Math.floor(t/16.5)%2?-1:1)*(1-2*ease(clamp((t%16.5-6)/2.4,0,1)));}
const draw=(c,img,x,y,w,h)=>c.drawImage(img,Math.round(x-w/2),Math.round(y-h),w,h);
function line(c,x,y,X,Y,color,width){c.strokeStyle=color;c.lineWidth=width;c.beginPath();c.moveTo(Math.round(x),Math.round(y));c.lineTo(Math.round(X),Math.round(Y));c.stroke();}
function text(c,s,x,y,size=19,color='#fff1ce'){c.fillStyle=color;c.font='bold '+size+'px Alegreya';c.fillText(s,x,y);}
export function sky(c,a,season,t,cam){
 a.skies[season].forEach((img,i)=>{const x=-Math.floor((cam*(.035+i*.105)+t*(i+1)*1.3)%2048);c.drawImage(img,x,-48,2048,692);if(x+2048<1280)c.drawImage(img,x+2048,-48,2048,692);});
 for(let i=0;i<6;i++){const x=(i*271+t*(5+i)-cam*.17+4000)%1580-160;draw(c,a.images['cloud'+(i+1)],x,95+i%3*45,160+i*11,40);}
}
import {drawWorldPolish} from "./polish.js";
export class Game {
 constructor(a,profile,chapter,mode,finish,sound){
  Object.assign(this,{a,chapter,mode,finish,sound,forge:mode==='story'&&chapter===1,width:mode==='endless'?1280:chapter===1?2400:2304,
   x:115,y:622,v:0,vy:0,face:1,grounded:true,air:0,anim:0,t:0,cam:0,bank:0,cargo:0,dodged:0,
   cooldown:0,dash:0,canopy:0,ward:0,swift:0,grace:0,useTime:0,flight:0,spawn:0,potionIn:5,wheatIn:1,lane:0,nextPotion:0,
   drops:[],items:[],sparks:[],ended:false,lastUse:false,paused:false});
  this.pass=mode==='story'&&chapter===2?new FrozenPass():null;
  this.siege=mode==='story'&&chapter===3?new Siege():null;
  this.stage=this.pass||this.siege;
  this.ground=this.stage?this.stage.ground:x=>ground(x,this.forge);
  if(this.stage){this.width=this.stage.width;this.x=this.stage.start;this.y=this.ground(this.x);}
  this.maxHP=this.hp=profile.owned.includes("Traveler's Flask")?115:100;this.recharge=profile.owned.includes('Swift Boots Charm')?1.1:1;
  this.hazard=mode==='endless'?1:({Easy:chapter===0?.60:.70,Medium:chapter===0?.78:1,Hard:chapter===0?1:1.28}[profile.difficulty]??1);
  this.speedScale=chapter===0&&profile.difficulty==='Medium'&&mode==='story'?.90:this.hazard;
  this.profile=profile;this.petX=this.x-52;this.fxTime=-10;this.sprite=a.composite(profile.outfit,profile.equippedHat);this.terrain=surface(this.width,720);const c=this.terrain.getContext('2d');c.imageSmoothingEnabled=false;
  for(let x=0;x<this.width;x++){let y=Math.round(this.ground(x));c.fillStyle=this.pass?'#36424d':this.siege?'#38343b':this.forge?'#503e31':'#443b31';c.fillRect(x,y,1,720-y);c.drawImage(a.sheets.floor[this.pass?12:0][1],x%32,0,1,8,x,y,1,12);
   c.fillStyle=this.pass?'#465461':this.siege?'#49424a':'#5c4938';for(let d=22+(Math.floor(x/8)*17)%23;y+d<720;d+=31)c.fillRect(x,y+d,1,2);}
 }
 floor(x){return this.siege?.progress===100&&x>=2120&&x<2320?579:this.ground(x);}
 get season(){return this.mode==='endless'?0:this.chapter;}
 get beat(){return this.t%16.5<4.5?'Calm Break':this.t%16.5<10?'Wind Shift & Build-Up':'Peak Squall';}
 context(){if(!this.grounded||this.flight)return '';if(this.mode==='endless')return '';if(this.stage)return this.stage.context(this);
  if(!this.forge){if(Math.abs(this.x-164)<=68&&this.cargo<3&&this.bank<12)return 'Take wheat';if(this.x>=2070&&this.x<2240&&this.cargo)return 'Load boat';}
  else{if(veins.some(v=>Math.abs(v-this.x)<56)&&this.cargo<3&&this.bank<12)return 'Mine ore';
   if(Math.abs(this.x-395)<54&&this.cargo)return 'Forge ore';if(Math.abs(this.x-532)<54&&this.bank>=12)return 'Board balloon';}
  return '';
 }
 end(won){if(!this.ended){this.ended=true;if(won)this.sound("stage_clear");this.finish(this,won);}}
 burst(x,y,color){for(let i=0;i<5;i++)this.sparks.push({x,y,vx:(Math.random()-.5)*105,vy:-40-Math.random()*100,life:.25,color});}
 step(dt,k){
  if(this.ended||this.paused)return;this.t+=dt;
  if(this.siege && this.shieldBefore!==undefined && this.shieldBefore!==this.siege.durability){
   if(!this.siege.durability)this.effect("debuff black");else if(this.shieldBefore<this.siege.durability)this.effect("buff blue");
  }
  if(this.hp<this.hpBefore)this.effect("blood");else if(this.hp>this.hpBefore)this.effect("hearts");
  if(this.pass && this.t-this.fxTime>1){if(this.pass.warmth===0)this.effect("debuff");else if(this.pass.warmth>this.warmBefore)this.effect("hearts");}
  this.hpBefore=this.hp;this.shieldBefore=this.siege?.durability;this.warmBefore=this.pass?.warmth;
  this.petX+=(this.x-this.face*52-this.petX)*(-Math.expm1(-6*dt));
  if(this.flight){this.flight+=dt;this.x+=(532-this.x)*Math.min(1,12*dt);this.y=568-660*(this.flight/2)**2;if(this.flight>=2)this.end(true);return;}
  const dir=Number(k.right)-Number(k.left);
  for(const key of ['dash','swift','canopy','grace','cooldown'])this[key]=Math.max(0,this[key]-dt*(key==='cooldown'?this.recharge:1));
  if(k.jump&&!this.lastJump&&this.grounded){this.sound("jump");this.vy=-530;this.grounded=false;}this.lastJump=k.jump;
  if(this.siege){this.siege.guard=!!k.shield&&this.siege.durability>0;if(this.siege.guard)this.dash=0;}
  if(!this.siege?.guard&&k.dash&&!this.lastDash&&!this.cooldown){this.sound("dash");this.effect("lines");this.dash=.36;this.cooldown=1.65;this.dashFace=dir||this.face;}this.lastDash=k.dash;
  const flooded=this.forge&&this.x>=1024&&this.x<1344&&this.y>=612;
  const speed=270*(this.siege?.guard ? .55 : 1)*(this.swift?1.5:(1-.06*this.cargo)*(flooded?.6:1));
  this.v=this.dash?this.dashFace*(speed+(420-speed)*Math.min(1,this.dash/.18)):this.v+clamp(dir*speed-this.v,-850*dt,850*dt);
  if(Math.abs(this.v)>1)this.face=Math.sign(this.v);
  const slope=this.grounded&&Math.abs(this.y-this.floor(this.x))<.01;
  this.x=clamp(this.x+this.v*dt,22,this.siege&&this.siege.progress<100?2112:this.width-22);let floor=this.floor(this.x);if(slope)this.y=floor;
  if(this.forge&&this.vy>=0)for(const [x,y,w] of piers)if(this.x+8>=x&&this.x-8<x+w&&this.y<=y+.01)floor=Math.min(floor,y);
  this.vy+=1450*dt;this.y+=this.vy*dt;this.grounded=this.y>=floor&&this.vy>=0;
  if(this.grounded){this.y=floor;this.vy=0;this.air=0;}else this.air+=dt;
  this.anim+=dt*(Math.abs(this.v)>8?Math.abs(this.v)/23:5);
  this.cam+=(clamp(this.x-640,0,this.width-1280)-this.cam)*(1-Math.exp(-8*dt));
  const action=this.context();
  const hp=this.hp,ward=this.ward;
  if(this.stage)this.stage.tick(this,dt,k);
  else if(k.use&&action){
   if(action==='Take wheat'&&!this.lastUse){this.cargo++;this.sound("pickup");}
   if(action==='Board balloon'&&!this.lastUse){this.flight=.001;this.sound("deposit");}
   if(action==='Forge ore'&&!this.lastUse){this.sound('work');this.deposit();this.burst(395,565,'#ffbd72');}
   if(action==='Load boat'||action==='Mine ore'&&Math.abs(this.v)<20){if(action==="Mine ore" && !this.useTime)this.sound("work");this.useTime+=dt;
    if(this.useTime>=(this.forge?.7:.6)){if(this.forge){this.cargo++;this.burst(this.x+this.face*25,this.y-45,'#e1ce9b');this.sound("pickup");}else this.deposit();this.useTime=0;}
   }else this.useTime=0;
  }else this.useTime=0;this.lastUse=k.use;
  if(this.mode==='story'&&this.chapter===0&&this.bank>=12&&this.x>=2240){this.end(true);return;}
  this.itemsTick(dt);this.weather(dt);
  for(const p of this.sparks){p.x+=p.vx*dt;p.y+=p.vy*dt;p.vy+=320*dt;p.life-=dt;}this.sparks=this.sparks.filter(p=>p.life>0);
  if(this.hp<hp)this.sound("hurt");if(this.ward<ward)this.sound("shield_block");
  if(this.hp<=0)this.end(false);
  else if((this.pass&&this.pass.remaining===0&&this.x>=2280)||(this.siege?.progress===100&&this.x>=2740))this.end(true);
 }
 deposit(){this.bank=Math.min(this.mode==='endless'?Infinity:12,this.bank+this.cargo);this.cargo=0;this.sound("deposit");}
 itemsTick(dt){
  this.potionIn-=dt*(this.mode==="endless"?1+Math.min(.4,this.bank*.01):1);if(this.potionIn<=0){this.potionIn=9;const x=this.forge?forgePotionSpots[Math.floor(Math.random()*forgePotionSpots.length)]:250+Math.random()*(this.width-460);
   const ledge=this.forge&&piers.find(([left,,w])=>x>=left&&x<left+w);
   this.items.push({x,y:(ledge?ledge[1]:this.ground(x))-24,type:this.nextPotion,life:13});this.nextPotion=(this.nextPotion+1)%4;}
  if(this.mode==='endless'){this.wheatIn-=dt*(1+Math.min(.4,this.bank*.01));if(this.wheatIn<=0){this.wheatIn=1.65;this.items.push({x:230+Math.random()*730,y:600,type:4,life:7});}
   if(this.x>=1035&&this.cargo)this.deposit();}
  this.items=this.items.filter(i=>{i.life-=dt;if(i.life<=0)return false;
   if(i.lock>0)i.lock-=dt;
   if(!(i.lock>0)&&Math.abs(i.x-this.x)<29&&Math.abs(i.y-(this.y-40))<60){
    if(i.type===4&&this.cargo===3)return true;
    if(i.type===0)this.canopy=8;if(i.type===1)this.ward=3;if(i.type===2)this.hp=Math.min(this.maxHP,this.hp+35);if(i.type===3)this.swift=7;if(i.type===4)this.cargo++;
    if(i.type<4)this.effect(i.type===2?"hearts pink":"buff blue");this.sound(i.type===4?"pickup":"heal");return false;
   }return true;});
 }
 weather(dt){
  this.spawn-=dt;const t=this.t%16.5,strong=.08+.92*ease(clamp(t>14.5?(16.5-t)/2:(t-4.5)/5.5,0,1)),phase=this.pass?(this.pass.remaining<30?2:this.pass.remaining<65?1:0):this.siege?(this.siege.progress>=75?2:this.siege.progress>=35?1:0):this.bank<5?0:this.bank<9?1:2;
  if(this.spawn<=0&&(!this.pass||this.pass.remaining>0)){let roll=Math.random(),heavy=(.09+.09*phase)*strong+(this.season===0&&phase===1?.12:0),gale=(this.season===1?.58:.44)*strong+.05;
   const type=roll<heavy?2:roll<heavy+gale?1:0,angle=(this.mode==="endless"?1+Math.min(.15,this.t/900):1)*(wind(this.t)*[5+4*strong,35+7*strong,10][type]+Math.random()*4-2)*Math.PI/180;
   const vy=(this.mode==="endless"?1+.07*Math.log1p(this.t/45):this.speedScale)*(this.pass ? .7 : 1)*[490,650,320][type]*(.82+.32*strong)*(.91+.18*Math.random()),drift=635*Math.tan(angle);
   const left=Math.max(0,this.cam-320)-Math.max(0,drift),right=Math.min(this.width,this.cam+1600)-Math.min(0,drift);
   this.lane=(this.lane+7)%17;this.drops.push({x:left+(right-left)*(this.lane+Math.random())/17,y:-12,vx:vy*Math.tan(angle),vy,type});
   this.spawn=(this.pass ? .34-.22*strong : this.siege ? .36-.23*strong : .24-.174*strong)*(.83+.34*Math.random())/(this.hazard*(1+.14*phase)*(this.mode==='endless'?1+.55*Math.log1p(Math.floor(this.t/45)):1));
  }
  this.drops=this.drops.filter(d=>{const old=d.y,oldX=d.x;d.x+=d.vx*dt;if(d.type===2)d.vy+=350*dt*this.speedScale**2;d.y+=d.vy*dt;
   if(this.siege&&d.x>=2540)return false;
   const hit=this.stage?.cover(oldX,old,d.x,d.y);
   if(hit){this.sparks.push({x:hit[0],y:hit[1],vx:0,vy:-28,life:.14,color:'#b2cfde'});return false;}
   let surface=this.siege&&d.x>=2120&&d.x<2320?(this.siege.progress===100?579:594):this.ground(d.x);
   const safe=this.stage?this.stage.sheltered(this):this.x>=48&&this.x<=196;
   if(this.forge){if(d.x>=1024&&d.x<1344)surface=Math.min(surface,612);for(const [x,y,w] of piers)if(d.x>=x&&d.x<x+w)surface=Math.min(surface,y);if(d.x>=2008&&d.x<=2360&&old<=374)surface=374;}
   if(!this.stage&&d.x>34&&d.x<202&&old<=480)surface=Math.min(surface,480);
   if(d.y>=surface){if(Math.abs(this.x-d.x)<128&&!safe&&d.x>=0&&d.x<=this.width&&surface!==374)this.dodged++;this.sparks.push({x:d.x,y:surface,vx:d.vx*.03,vy:-32,life:.12,color:'#abc6ca'});return false;}
   if(this.canopy&&Math.abs(d.vx/d.vy)<.466&&Math.abs(d.x-this.x)<56&&d.y>=this.y-130&&old<=this.y-114){this.burst(d.x,d.y,'#ffe398');return false;}
   if(Math.abs(d.x-this.x)<22&&d.y>=this.y-84&&d.y<=this.y){
    if(safe||this.grace)return false;
    if(this.siege?.guard&&d.type===2){this.sound("shield_block");this.burst(d.x,d.y,'#fff2be');return false;}
    if(this.ward){this.ward--;this.burst(d.x,d.y,'#94edee');}else{this.hp=Math.max(0,this.hp-Math.round(this.hazard*(this.pass?[8,10,12]:[10,15,25])[d.type]));if(this.pass)this.pass.warmth=Math.max(0,this.pass.warmth-[14,17,20][d.type]);
    if(!this.stage&&d.type===2&&this.cargo){
     this.cargo--;const x=clamp(this.x-60*this.face,25,this.width-25);
     this.items.push({x,y:ground(x,this.forge)-18,type:4,life:7,lock:.65});
    }}
    this.grace=.35;return false;
   }return true;});
 }
 effect(id){this.fx=id;this.fxTime=this.t;}
 render(c){
  const a=this.a,t=this.t,im=a.images,cam=Math.round(this.cam);
  sky(c,a,this.siege?0:this.season,t,cam);if(this.mode==="endless"){c.fillStyle=`rgba(20,29,48,${Math.min(.275,t/1020)})`;c.fillRect(0,0,1280,640);}
  if(this.pass){const fade=Math.max(0,1-Math.max(0,t-95)/3),g=c.createLinearGradient(0,0,0,650);g.addColorStop(0,`rgba(14,31,58,${.81*fade})`);g.addColorStop(1,`rgba(37,58,84,${.62*fade})`);c.fillStyle=g;c.fillRect(0,0,1280,720);}
  else if(this.stage){
   c.fillStyle=this.siege?'rgba(22,19,48,.64)':`rgba(36,51,78,${.15+.39*Math.max(0,1-Math.max(0,t-95)/2)})`;c.fillRect(0,0,1280,720);
  }
  c.save();c.translate(-cam+(this.siege?.shake>0?Math.round(4*Math.sin(t*90)):0),0);
  const prop=(img,x,w,h,bottom=this.ground(x))=>draw(c,img,x,bottom,w,h);
  if(this.stage){if(this.pass){prop(a.pine,1285,65,110);prop(a.ores[0],1323,49,24);}c.drawImage(this.terrain,0,0);if(this.pass)winterWorld(c,this,prop);else siegeWorld(c,this,prop);}
  else{
  if(!this.forge){
   c.save();c.globalAlpha=.55;prop(a.house,297,105,100);
   const species=['Tree1', 'Birch1', 'Weeping Willow1', 'Flowering Tree'];
   for(const [x,s,scale] of [[337, 0, 112], [412, 1, 91], [453, 3, 86], [664, 2, 108], [733, 1, 96], [897, 0, 113], [1218, 3, 89], [1360, 1, 92], [1419, 2, 114], [1503, 0, 99], [1724, 3, 109], [1771, 1, 85], [1922, 0, 103]]){
    const image=im[species[s]],h=Math.floor(scale*1.5),w=Math.floor(h*image.width/image.height);
    c.save();c.translate(x,this.ground(x));c.scale(x%2?-1:1,1);c.drawImage(image,-Math.floor(w/2),-h,w,h);c.restore();
    prop(a.riverBush,x+37,38,24);prop(a.grass,x-21,31,19);
   }
   for(const x of [78,this.mode==='endless'?1065:2095])prop(a.torch[Math.floor(t*8)%6],x,40,52);
   if(t%16.5<4.5)for(let i=0;i<4;i++)c.drawImage(im['birds'+(i+1)],cam+(t*42+i*148)%1450-70,105+14*i,40,26);
   c.restore();}
  if(this.forge)for(const x of [660,940,1480,1830])prop(im[this.forge?'Weeping Willow2':'Tree1'],x,205,178);
  c.drawImage(this.terrain,0,0);
  for(let x=35;x<this.width;x+=73)prop(a.grass,x,32,25);
  prop(im[this.forge?'Large Tent':'Small Tent'],120,192,this.forge?224:171);
  const fire=a.sheets[this.forge?'campfire':'campfire_with_food'].flat();prop(fire[Math.floor(t*12)%fire.length],222,60,60);
  if(this.forge){
   const f=Math.floor(t*8)%6;prop(a.furnace[1][f],1670,66,63);prop(a.furnace[0][f],281,94,94);prop(a.furnace[1][f],335,92,92);prop(im.Workbench,395,88,88);
   const tier=Math.floor(this.bank/4),bottom=622-tier*18-660*(this.flight/2)**2;
   if(!this.flight)for(const s of [-1,1])line(c,532+s*48,620,532+s*8,bottom-19,'#644f3d',3);
   prop(im['hot air balloon'],532,90+tier*12,140+tier*18,bottom);
   for(const [x,y,w] of piers){for(const dx of [9,w-9])line(c,x+dx,y,x+dx,ground(x+dx,true),'#604632',12);line(c,x,y+4,x+w,y+4,'#a38759',9);}
   for(let x=1024;x<1344;x+=4){c.fillStyle='#296878';c.fillRect(x,612,4,Math.max(0,ground(x+2,true)-612));}
   const water=a.sheets.animated_water_tiles[2];for(let x=1024;x<1344;x+=32)c.drawImage(water[(Math.floor(t*8)+x/32)%water.length],x,612,32,12);
   c.fillStyle='#54483e';c.beginPath();for(const [x,y] of [[2010,380],[2070,357],[2150,366],[2260,331],[2400,350],[2400,526],[2010,526]])c.lineTo(x,y);c.fill();
   c.fillStyle='#302e2d';c.fillRect(2030,386,306,140);for(const x of [2064,2340])line(c,x,380,x,526,'#815f40',13);
   line(c,2008,380,2360,380,'#9c7850',13);prop(a.torch[f],2102,48,48);
   veins.forEach((x,i)=>prop(a.ores[[0,3,2][i]],x,[76,96,62][i],[68,84,56][i]));
  }else{
   const boat=this.mode==='endless'?1130:2120;prop(a.sheets.boat[0][0],boat,232,95);
   for(let i=0;i<Math.min(12,this.bank);i++)prop(a.bundle,boat-40+(i%6)*15,17,22,593-Math.floor(i/6)*13);
   for(let i=0;i<4;i++)prop(a.bundle,157+i*10,21,31);
  }
  }
  for(const i of this.items){if(i.life<1.5&&Math.floor(t*10)%2)continue;
   if(i.type===4)prop(this.forge?a.ores[0]:a.bundle,i.x,23,32,i.y+16);else{c.fillStyle=['#ebc15f','#69ced8','#b65d64','#83b775'][i.type];c.fillRect(i.x-12,i.y-14,24,28);prop(a.potion,i.x,18,24,i.y+12);}}
  drawWorldPolish(c,this);
  const row=this.sprite[!this.grounded?a.anim.jump:Math.abs(this.v)>8?a.anim.run:a.anim.idle];
  const sprite=row[this.grounded?Math.floor(this.anim)%row.length:Math.min(row.length-1,Math.floor(this.air*9))];
  c.save();c.translate(Math.round(this.x),Math.round(this.y));c.scale(-this.face*2,2);if(this.grace&&Math.floor(t*18)%2)c.globalAlpha=.55;
  c.drawImage(sprite,-40,-sprite.feet);c.restore();
  if(this.fx && t-this.fxTime<.5)c.drawImage(a.sheets["Character effects "+this.fx][0][Math.floor((t-this.fxTime)*10)],this.x-80,this.y-128,160,128);
  if(this.stage)stageAction(c,this);
  if(this.forge&&this.useTime){c.save();c.translate(this.x+this.face*13,this.y-43);c.scale(this.face,1);c.rotate((-55+100*clamp((this.useTime-.29)/.17,0,1))*Math.PI/180);line(c,0,0,12,-22,'#aa8357',5);line(c,3,-25,19,-19,'#d5d5c4',5);c.restore();}
  if(this.canopy||this.ward){c.strokeStyle=this.ward?'#8bf4ff':'#ffe595';c.lineWidth=4;c.beginPath();c.ellipse(this.x,this.y-(this.ward?50:100),55,this.ward?60:30,0,Math.PI,this.ward?3*Math.PI:2*Math.PI);c.stroke();}
  for(const d of this.drops){if(this.pass){
    line(c,d.x,d.y,d.x-18*d.vx/d.vy,d.y-18,"#172d469b",2);
    if(d.type===2){c.fillStyle='#101d37';c.fillRect(Math.round(d.x)-4,Math.round(d.y)-4,8,8);c.fillStyle='#dbfaff';c.fillRect(Math.round(d.x)-3,Math.round(d.y)-2,6,4);c.fillRect(Math.round(d.x)-2,Math.round(d.y)-3,4,6);c.fillStyle='#ffffff';c.fillRect(Math.round(d.x)-2,Math.round(d.y)-2,2,2);}
    else{let dx=13*d.vx/d.vy;line(c,d.x,d.y,d.x-dx,d.y-13,'#101d37',6);line(c,d.x,d.y-1,d.x-dx,d.y-12,'#e3fbff',2);}continue;
   }const len=[10,14,12][d.type];line(c,d.x,d.y,d.x-len*d.vx/d.vy,d.y-len,['#abc6cf','#c4d8e1','#669db0'][d.type],d.type===2?3:2);}
  for(const s of this.sparks){c.fillStyle=s.color;c.fillRect(s.x,s.y,3,2);}
  c.restore();
  if(this.useTime>0){
   const fraction=Math.min(1,this.useTime/(this.forge?.7:.6)),x=Math.round(this.x-this.cam)-24,y=Math.round(this.y)-112;
   c.fillStyle='#17282f';c.fillRect(x,y,48,7);c.fillStyle='#ebc677';c.fillRect(x+1,y+1,46*fraction,5);
  }
  if(this.pass && this.pass.warmth<=25){const ice=c.createRadialGradient(640,360,190,640,360,715);ice.addColorStop(0,'transparent');ice.addColorStop(1,'#9cdaffd9');c.fillStyle=ice;c.fillRect(0,0,1280,720);}
  if(this.siege?.bolt>.13){c.fillStyle='#f3f2ff55';c.fillRect(0,0,1280,720);}
  if(this.hp<=20){const v=c.createRadialGradient(640,360,180,640,360,700);v.addColorStop(0,'transparent');v.addColorStop(1,'rgba(160,8,40,'+(.4+.22*Math.sin(t*7))+')');c.fillStyle=v;c.fillRect(0,0,1280,720);}
  c.fillStyle='#13282de8';c.fillRect(18,16,332,83);
  for(const [i,f,color] of [[0,this.hp/this.maxHP,'#dc7565'],[1,this.canopy?this.canopy/8:1-this.cooldown/1.65,'#7bbcc9'],[2,this.mode==='endless'?t%45/45:this.pass?1-this.pass.remaining/95:this.siege?this.siege.progress/100:this.bank/12,'#d4ae69']]){c.fillStyle='#405157';c.fillRect(117,29+i*22,216,10);c.fillStyle=color;c.fillRect(117,29+i*22,216*f,10);}
  c.drawImage(a.sheets.Coin[0][Math.floor(t*8)%12],890,24,24,24);text(c,String(this.profile.coins),918,44);
  if(this.mode==='story')text(c,this.profile.difficulty,1010,44);text(c,'HP '+this.hp,29,40,16);text(c,this.canopy?'Canopy':'Dash',29,62,16);text(c,this.siege?Math.floor(this.siege.progress)+'%':'Bank '+this.bank,29,84,16);
  c.fillStyle='#16292fdd';c.fillRect(390,17,495,39);text(c,this.beat+'   '+(wind(t+1.5)>0?'→':'←'),405,43);
  c.fillStyle='#16292fe6';c.fillRect(492,657,296,48);text(c,'Cargo',506,688);for(let i=0;i<(this.siege?1:3);i++){c.strokeStyle='#b49a68';c.strokeRect(591+i*52,664,43,33);if(i<this.cargo)draw(c,this.pass?a.wood:this.siege?a.wrench:this.forge?a.ores[0]:a.bundle,612+i*52,695,30,29);}
  if(this.pass){
   const sec=Math.ceil(this.pass.remaining);c.fillStyle='#152733e6';c.fillRect(18,100,332,43);
   text(c,'Warmth',29,128,16);c.fillStyle='#45596a';c.fillRect(117,114,216,12);
   c.fillStyle=this.pass.warmth<=25?'#98d9ff':'#f2b773';c.fillRect(117,114,2.16*this.pass.warmth,12);
   text(c,sec?'Blizzard Passing: '+Math.floor(sec/60)+':'+String(sec%60).padStart(2,'0'):'Blizzard Cleared — Walk East to the Fortress →',384,83,18);
  }else if(this.siege){
   c.fillStyle='#16292fe6';c.fillRect(884,58,340,35);text(c,'Black cyclone',900,82);
   c.fillRect(797,562,415,35);text(c,'Shield · Hold (E) to interact',813,586,17);
   text(c,'Shield '+this.siege.durability+'/5',28,121,18);
   text(c,this.siege.banner?'Wrench Broke! Grab another Wrench at Camp ←':this.siege.interrupted?'Release HOLD to regain grip':this.siege.progress===100?'Sanctuary courtyard →':this.cargo?'Lower the drawbridge →':'Collect a wrench at camp ←',391,83,18);
  }else text(c,this.mode==='endless'?'Survive · Bank at boat':this.forge?(this.bank===12?'Board the balloon ←':this.cargo?'← Forge at workbench':'Mine ore →'):(this.bank===12?'Board the boat →':this.cargo?'Load boat →':'Take wheat at camp'),392,83,18);
 }
}
