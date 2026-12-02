export const lines=[
 ["The black rain is rising fast. I need to load the wheat onto the boat before the riverbank floods.","Stay under the tent when the squall peaks, then sprint for the dock."],
 ["That forge ridge is my only ticket over the mountains—if I can patch that balloon.","Mine iron in the eastern cave, forge the parts at camp, and lift off."],
 ["Made it over the peaks, but this blizzard cuts straight through the bone.","Keep the bonfire fed with fallen timber and eastern pines until the storm breaks."],
 ["The Sanctuary Fortress! Why are the watchtowers firing—they think I'm a storm-raider!","Keep the Battle Shield up, grab wrenches from camp, and lower that drawbridge."]
];
export function pet(c,a,id,x,y,moving,face,time){
 const sheet=a.sheets[id];if(!sheet)return;
 const wisp=id==='Wisp with outline',row=sheet[moving&&!wisp?1:0];
 c.save();c.translate(Math.round(x),Math.round(y));const baseFacesLeft=id==="GandalfHardcore fat cat";c.scale(baseFacesLeft?-face:face,1);
 if(wisp){c.translate(0,-72+4*Math.sin(time*3));c.fillStyle='#51dcf230';c.beginPath();c.ellipse(0,-16,22,20,0,0,Math.PI*2);c.fill();}
 c.drawImage(row[Math.floor(time*(moving?10:6))%row.length],-32,-64,64,64);c.restore();
}
export function drawWorldPolish(c,g){
 const id=g.profile.equippedCompanion;
 pet(c,g.a,id,g.petX,id==='Wisp with outline'?g.y:g.floor(g.petX),Math.abs(g.v)>5,g.face,g.t);
 if(g.mode!=='story')return;
 let x=g.bank>=12?2240:g.cargo?2120:164;
 if(g.forge)x=g.bank>=12?532:g.cargo?395:2208;
 if(g.pass)x=!g.pass.remaining?2280:g.cargo?300:g.pass.logs[0]??g.pass.trees.find(p=>!p.cut)?.x??300;
 if(g.siege)x=g.siege.progress>=100?2740:g.cargo?2040:[78,314,461][g.siege.tools.indexOf(true)]??2040;
 c.drawImage(g.a.sheets['Quest marker'][0][Math.floor(g.t*9)%16],x-24,g.floor(x)-146+4*Math.sin(g.t*3),48,48);
}
export function travel(c,g,age){
 const {a,chapter}=g,t=Math.min(1,age/6),x=160+840*t;const ridge=u=>Math.round(495-46*u/1280+12*Math.sin(u/175));let y=470-(chapter===1?180*t:0);
 a.skies[chapter===2?2:0].forEach((layer,i)=>c.drawImage(layer,-t*(60+i*20),0,1700,720));
 c.fillStyle=chapter===1?'rgba(175,205,225,'+(.57*t)+')':'rgba(28,28,52,'+(.25+.22*t)+')';c.fillRect(0,0,1280,720);
 for(let i=0;i<6;i++)c.drawImage(a.images['cloud'+(i+1)],(1600+i*266-age*(18+i*8))%1600-150,i%3*63,260,100);
 if(chapter===0){
  c.fillStyle='#30394a';c.beginPath();c.moveTo(920,520);c.lineTo(1080-t*75,290);c.lineTo(1280,230);c.lineTo(1280,520);c.fill();
  for(let i=-1;i<22;i++)c.drawImage(a.sheets.animated_water_tiles[2][Math.floor(age*7)%20],i*64-t*63,490,65,240);
  c.strokeStyle='#9aaeba';c.beginPath();for(let i=0;i<75;i++){const xx=(i*73+age*100)%1280,yy=(i*191+age*360)%510;c.moveTo(xx,yy);c.lineTo(xx-2,yy-10);}c.stroke();
  c.drawImage(a.sheets.boat[0][0],x-104,y-40,210,95);for(let i=0;i<3;i++)c.drawImage(a.bundle,x+24+i*13,y,24,27);
 }else if(chapter===1){
  c.drawImage(a.images['hot air balloon'],x-100,y-238,200,260);c.fillStyle='rgba(235,250,255,'+t+')';for(let i=0;i<70;i++)c.fillRect((i*37+age*66)%1280,(i*67+age*44)%620,2,2);
 }else{
  c.globalAlpha=.35+.5*t;c.drawImage(a.skies[0][2],690-80*t,58,660,415);c.globalAlpha=1;
  for(let i=0;i<12;i++){const u=i*123-45*t,h=80+i%4*26;c.drawImage(a.pine,u,ridge(u)-h,86,h);}
  for(let u=0;u<1280;u+=2){const h=ridge(u);c.fillStyle='#47515e';c.fillRect(u,h,2,720-h);c.fillStyle='#d7e6ee';c.fillRect(u,h,2,7);}y=ridge(x);
  if(Math.sin(age*3)>.99){c.fillStyle='#e1e6ff30';c.fillRect(0,0,1280,720);}
 }
 const row=g.sprite[chapter===2?2:0];const frame=row[Math.floor(age*9)%row.length];
 if(chapter===1){const rim=y-16;c.save();c.beginPath();c.rect(x-27,rim-58,54,58);c.clip();c.drawImage(frame,x-60,rim-63,120,96);c.restore();}
 else if(chapter===2){c.save();c.translate(x,y);c.scale(-2,2);c.drawImage(frame,-40,-frame.feet);c.restore();pet(c,a,g.profile.equippedCompanion,x-50,ridge(x-50),true,1,age);}
 else{c.drawImage(frame,x-80,y-112,160,128);pet(c,a,g.profile.equippedCompanion,x-50,y,false,1,age);}
 c.fillStyle='#141a23dd';c.fillRect(0,625,1280,95);c.fillStyle='#f0d8a7';c.font='bold 34px Almendra';c.fillText(['River Passage','Above the Clouds','Approach to the Fortress'][chapter],80,680);
}
