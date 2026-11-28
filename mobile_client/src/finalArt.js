import {spots,sheds,crates} from './finalStages.js';
const rect=(c,x,y,w,h,color)=>{c.fillStyle=color;c.fillRect(Math.round(x),Math.round(y),w,h);};
function line(c,x,y,X,Y,color,width=3){c.strokeStyle=color;c.lineWidth=width;c.beginPath();c.moveTo(x,y);c.lineTo(X,Y);c.stroke();}
function glow(c,x,y,r,color){if(r<=0)return;const grad=c.createRadialGradient(x,y,1,x,y,r);grad.addColorStop(0,color);grad.addColorStop(1,'transparent');c.fillStyle=grad;c.fillRect(x-r,y-r,2*r,2*r);}
function masonry(c,x,y,w,h){
 c.save();c.beginPath();c.rect(x,y,w,h);c.clip();rect(c,x,y,w,h,'#272935');
 for(let j=0;j<h/12;j++)for(let i=-1;i<w/26;i++){
  let X=x+i*26+j%2*13,Y=y+j*12;rect(c,X,Y,25,11,(i+j)%2?'#404654':'#38404f');rect(c,X+2,Y,19,1,'#585e69');
 }c.restore();
}
export function winterWorld(c,g,prop){
 const a=g.a,s=g.pass,t=g.t;
 for(const x of [32,397,488,890,1030,1380,1620])prop(a.pine,x,113,142+x%66);
 for(const side of [-1,1])line(c,90+side*12,568,90+side*51,602,'#62514b');
 prop(a.images['hot air balloon'],90,104,182);prop(a.winterTent,222,144,144);
 for(const x of s.logs){prop(a.wood,x,42,24);rect(c,x-10,s.ground(x)-20,15,2,'#dceaf1');}
 for(const tree of s.trees){
  if(tree.cut){rect(c,tree.x-9,s.ground(tree.x)-15,18,15,'#685344');rect(c,tree.x-10,s.ground(tree.x)-17,21,4,'#dbe5ea');}
  else prop(a.pine,tree.x+(tree===s.target?Math.round(2*Math.sin(s.chop*44)):0),tree.h*.7,tree.h);
 }
 const level=s.fuel/100;glow(c,300,597,s.radius,'rgba(255,158,53,.49)');
 if(s.fuel){const size=32+56*level,frames=a.sheets.campfire;let i=Math.floor(t*12)%40;prop(frames[Math.floor(i/5)][i%5],300,size,size);}
 else{rect(c,283,600,32,5,'#a96344');for(let i=0;i<4;i++){let age=(t*.6+i*.25)%1;rect(c,296+age*9,594-age*35,4,4,'#94929a');}}
 prop(a.torch[Math.floor(t*9)%6],349,58,58);
 rect(c,265,505,70,8,'#323537');rect(c,267,507,66*level,4,'#f7b65b');
 const y=s.ground(2280);rect(c,2276,y-70,8,70,'#635546');rect(c,2233,y-78,96,29,'#68636a');c.fillStyle='#fff1c9';c.font='15px monospace';c.fillText('Fortress →',2237,y-58);
}
export function siegeWorld(c,g,prop){
 const a=g.a,s=g.siege,t=g.t,im=a.images;
 for(let i=0;i<16;i++){let x=32+129*i,h=150+i*67%110;prop(a.trees[i%5],x,h,h);}
 for(let x=28;x<2100;x+=58)prop(a.grass,x,35,26);
 for(const x of sheds){const y=s.ground(x);
  for(const side of [-1,1]){line(c,x+50*side,y,x+50*side,y-132+7*side,'#58463e',13);line(c,x+50*side,y-88,x+20*side,y-127,'#715647',7);}
  line(c,x-67,y-141,x+67,y-123,'#443c42',14);line(c,x-67,y-147,x+67,y-129,'#726c70');
  glow(c,x+24,y-99,47,'#e7a34370');rect(c,x+20,y-108,8,13,'#ffd882');prop(a.crate,x-48,38,35);
 }
 for(const x of crates)prop(a.crate,x,48,38);
 prop(a.siegeTent,166,205,199);prop(a.cooking[Math.floor(t*8)%a.cooking.length],189,90,90);
 prop(im.Workbench,314,96,96);prop(a.crate,78,45,40);prop(a.crate,461,48,48);
 spots.forEach((x,i)=>{if(s.tools[i])prop(a.wrench,x,28,28,s.ground(x)-(i===1?55:40));});
 const water=a.sheets.animated_water_tiles[2];rect(c,2120,594,200,71,'#294958');
 for(let i=0;i<10;i++)c.drawImage(water[(Math.floor(t*8)+i)%water.length],2120+i*20,594,20,71);
 rect(c,2120,594,200,71,'#22263766');masonry(c,2108,579,12,86);masonry(c,2320,579,14,86);
 glow(c,2680,512,212,'#f5ad4f73');masonry(c,2530,579,290,19);
 prop(a.house,2615,145,145);prop(a.house,2760,118,118);prop(im['Flowering Tree'],2700,135,157);prop(im.Bonsai,2783,65,64);prop(a.garden,2564,40,84);
 masonry(c,2340,390,184,30);masonry(c,2440,419,80,160);
 for(let x=2340;x<2520;x+=24)masonry(c,x,379,13,14);
 for(const [i,tower] of s.towers.entries()){
  const {x,y}=tower,top=y+32;masonry(c,x-32,top,64,579-top);masonry(c,x-39,top-6,78,13);
  for(let j=0;j<4;j++)masonry(c,x-37+j*21,top-17,11,14);
  rect(c,x-4,top+33,8,20,'#171e2a');glow(c,x+14,488,48,'#ffae4b77');prop(a.torch[Math.floor(t*9)%6],x+14,45,45,505);
  const shooting=s.progress<100&&(tower.draw>0||tower.release>0),row=a.sheets[i?'archer_black':'archer_red'][shooting?1:0];
  const frame=shooting?tower.release>0?Math.min(10,8+Math.floor((.24-tower.release)/.08)):Math.min(7,Math.floor(tower.draw/.09)):Math.floor(t*6+i)%row.length;
  c.save();c.translate(x+42,top-5);c.scale(-1.6,1.6);c.drawImage(row[frame],0,-64);c.restore();
 }
 prop(im['Angel Statue'],2412,59,76,390);
 c.save();c.beginPath();c.rect(2378,418,62,161);c.clip();for(let x=2378;x<2440;x+=9)rect(c,x,416-s.gate*170,4,166,'#676773');
 for(let y=430;y<579;y+=37)rect(c,2378,y-s.gate*170,65,5,'#484854');c.restore();
 const angle=(1-s.progress/100)*Math.PI/2;c.save();c.translate(2320,579);c.rotate(angle);
 rect(c,-200,0,200,14,'#493930');for(let x=-200;x<0;x+=12)rect(c,x,0,11,10,'#9d7958');c.restore();
 line(c,2040,534,2320-198*Math.cos(angle),579-198*Math.sin(angle),'#9a9ba2',2);
 line(c,2014,579,2040,518,'#715448',11);line(c,2065,579,2040,518,'#624c40',11);
 c.save();c.translate(2040,534);c.rotate(s.progress*.32);c.fillStyle='#5c626b';c.beginPath();c.arc(0,0,15,0,7);c.fill();for(let i=0;i<8;i++){rect(c,-3,-18,6,6,'#899198');c.rotate(Math.PI/4);}line(c,0,0,19,-12,'#d4b991',4);c.restore();
 if(s.progress===100){rect(c,2260,269,207,27,'#ede0c0');c.fillStyle='#332c32';c.font='17px monospace';c.fillText('Hold fire! Survivor!',2265,289);}
}
export function stageAction(c,g){
 const s=g.siege,p=g.pass;
 if(p?.target){
  c.save();c.translate(g.x+14*g.face,g.y-45);c.scale(g.face,1);c.rotate(-.9+1.9*Math.sin(p.chop*6)**2);
  c.drawImage(g.a.axe,-12,-31,31,39);c.restore();
 }
 if(!s)return;
 if(s.guard||(s.cranking&&s.durability)){
  c.save();c.translate(g.x+19*g.face,g.y-49);c.scale(g.face,1);c.rotate(-.24);
  c.beginPath();for(const [x,y] of [[-11,-20],[10,-18],[13,-9],[10,12],[0,22],[-10,13]])c.lineTo(x,y);c.closePath();
  c.fillStyle='#805a41';c.fill();c.strokeStyle='#bec8ce';c.lineWidth=3;c.stroke();rect(c,-3,-4,7,8,'#a3b0ba');c.restore();
 }
 for(const a of s.arrows){c.save();c.translate(a.x,a.y);c.rotate(Math.atan2(a.vy,a.vx));c.drawImage(g.a.sheets.archer_arrow[0][0],-36,-3,36,6);c.restore();}
 if(s.warning>=0){
  let x=s.targetX,y=s.ground(x),hot=s.warning>=2.5,color=hot?'#ffe49a':'#b2eaff';c.save();
  c.strokeStyle=color;c.lineWidth=hot?2.5+Math.sin(g.t*24):2;c.setLineDash([4,4]);c.beginPath();c.ellipse(x,y-4,42,9,0,0,Math.PI*2);c.stroke();c.setLineDash([]);
  c.beginPath();c.ellipse(x,y-4,45,12,0,-Math.PI/2,-Math.PI/2+s.warning*Math.PI/2);c.stroke();
  for(let i=0;i<(hot?13:5);i++)rect(c,x-38+(i*27+g.t*44)%76,y-5-10*Math.abs(Math.sin(g.t*(hot?24:10)+i)),2,5,color);
  c.fillStyle=color;c.font='bold 16px monospace';c.fillText((4-s.warning).toFixed(1)+'s',x-19,y-30);c.restore();
 }
 if(s.bolt){let x=s.targetX,y=0;for(let i=1;i<=13;i++){const nx=s.targetX+(i===13?0:i*71%83-41),ny=s.ground(s.targetX)*i/13;line(c,x,y,nx,ny,'#bac7ff',8);line(c,x,y,nx,ny,'#ffffff',3);x=nx;y=ny;}}
}
