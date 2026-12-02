import {props,skies,sheetNames,catalog,layerPath} from './catalog.js';
const root='./assets/';
export function surface(w,h){const c=document.createElement('canvas');c.width=w;c.height=h;return c;}
function cut(im,x,y,w,h){const c=surface(w,h);c.getContext('2d').drawImage(im,x,y,w,h,0,0,w,h);return c;}
const load=path=>new Promise((ok,fail)=>{const im=new Image();im.onload=()=>ok(im);im.onerror=()=>fail(Error('Missing sprite: '+path));im.src=root+path;});
export async function assets(){
 const response=await fetch(root+'asset_manifest.json');if(!response.ok)throw Error('Sprite manifest unavailable');
 const manifest=await response.json(),images={},layers={},sheets={};
 const entries=Object.entries(props).concat(skies.flat().map(p=>[p,p]),sheetNames.map(k=>[k,manifest.sheets[k].path]));
 await Promise.all(entries.map(async ([k,p])=>{images[k]=await load(p);}));
 await Promise.all(catalog.slice(0,5).flatMap((items,c)=>items.map(async id=>{layers[id]=await load(layerPath(c,id));})));
 function slice(im,s){return Array.from({length:s.rows},(_,r)=>Array.from({length:s.frames_per_row?.[r]??s.columns},(_,i)=>cut(im,i*s.frame_width,r*s.frame_height,s.frame_width,s.frame_height)));}
 for(const k of sheetNames)sheets[k]=slice(images[k],manifest.sheets[k]);
 await Promise.all(Object.entries(manifest.polish_sheets).map(async ([id,s])=>{sheets[id]=slice(await load(s.path),s);}));
 await Promise.all(Object.values(manifest.hat_layers).filter(s=>s.path.includes('/Male Hat/')).map(async s=>{
  layers[s.path.split('/').pop().slice(0,-4)]=await load(s.path);
 }));
 function composite(outfit,hat){
  const c=surface(800,448),ctx=c.getContext('2d');ctx.imageSmoothingEnabled=false;
  for(const i of [0,3,2,4,1])ctx.drawImage(layers[outfit[i]],0,0);
  if(layers[hat])ctx.drawImage(layers[hat],0,0);
  const rows=slice(c,manifest.sheets.p1);
  for(const frames of rows)for(const f of frames){const pixels=f.getContext('2d').getImageData(0,0,80,64).data;let n=80*64-1;while(n>=0&&!pixels[4*n+3])n--;f.feet=1+Math.floor(n/80);}
  return rows;
 }
 const ar=manifest.regions.potion,potion=cut(images['Alchemy Decor'],ar.x,ar.y,ar.width,ar.height);
 function tint(source,filter){
  const out=surface(source.width,source.height),c=out.getContext('2d');
  c.filter=filter;c.drawImage(source,0,0);return out;
 }
 const pineSource=images['Large Pine Tree'],pine=surface(pineSource.width,pineSource.height),pc=pine.getContext('2d');
 for(let y=0;y<pine.height;y++)pc.drawImage(pineSource,0,y,pine.width,1,Math.round(-42+85*y/(pine.height-1)),y,pine.width,1);
 const winterTent=cut(images['Small Tent'],0,0,64,64),tc=winterTent.getContext('2d');
 const cloth=tc.getImageData(0,0,64,64),pixels=cloth.data;
 for(let x=0;x<64;x++){
  let ridge=64;
  for(let y=0;y<64;y++){
   const i=4*(y*64+x);if(!pixels[i+3])continue;
   ridge=Math.min(ridge,y);
   const light=(11*pixels[i]+16*pixels[i+1]+5*pixels[i+2])/32;
   let rgb=[11+light/5,23+light/4,34+light/3];
   if(ridge<30&&(y-ridge<1+Math.floor(x/4)%3||(y>=28&&y<30&&x%11<8)))rgb=y===ridge?[238,246,247]:[174,199,211];
   pixels.set(rgb,i);
  }
 }
 tc.putImageData(cloth,0,0);
 const axe=surface(12,15),blade=axe.getContext('2d');
 const axeRows=['    ..','    .h....','    .h.sww.','    .h.ssw..','    .h.sssw.','    .h..ssw.','    .h. ...',...Array(7).fill('    .h.'),'     ..'];
 const colors={'.':'#353745',h:'#916145',s:'#9eafb7',w:'#dce7e8'};
 axeRows.forEach((row,y)=>[...row].forEach((pixel,x)=>{if(colors[pixel]){blade.fillStyle=colors[pixel];blade.fillRect(x,y,1,1);}}));
 const cooking=Array.from({length:images['Cooking area'].width/64},(_,i)=>cut(images['Cooking area'],i*64,0,64,64));
 const wrench=surface(16,16),wc=wrench.getContext('2d');
 for(const [y,row] of ['          ###','         ##    #','        ##    ##','        ##   ###','        ### ###','         #####','        #####','       ###','      ###','     ###','    ###','   ###','  ###',' ###',' ###','  #'].entries()){
  for(let x=0;x<row.length;x++)if(row[x]==='#'){wc.fillStyle=row[x-1]==='#'?'#96a4ab':'#e2e4d5';wc.fillRect(x,y,1,1);}
 }
 return {audio:manifest.audio,riverBush:cut(images.Decor,0,448,64,32),images,sheets,winterTent,axe,wrench,cooking,pine:tint(pine,'grayscale(.8) brightness(1.35)'),wood:cut(images.Decor,200,74,48,23),
  siegeTent:tint(images['Large Tent'],'grayscale(.6) brightness(.65)'),trees:['Tree1','Tree2','Tree3','Tree4','Birch2'].map(k=>tint(images[k],'saturate(.5) brightness(.5)')),
  crate:cut(images.Decor,0,0,32,32),garden:cut(images['Garden Decorations'],128,16,32,112),house:cut(images['House Tiles'],0,0,224,224),skies:skies.map(keys=>keys.map(k=>images[k])),composite,anim:manifest.sheets.p1.animation_rows,
  grass:cut(images['Tall Grass'],0,0,32,32),bundle:cut(sheets.wheat[0][7],2,16,12,15),potion,
  ores:[0,1,2,3].map(i=>cut(images.Ores,i%2*64,Math.floor(i/2)*64,64,64)),
  furnace:[0,1].map(r=>Array.from({length:6},(_,i)=>cut(images['Furnace and Sawmill'],i*64,r*64,64,64))),
  torch:Array.from({length:6},(_,i)=>cut(images.Torch,i*32,32,32,32))};
}
