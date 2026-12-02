import {readFile,copyFile,mkdir,readdir} from 'node:fs/promises';
import {dirname} from 'node:path';
import {catalog,layerPath,props,skies,sheetNames} from '../src/catalog.js';
const manifest=JSON.parse(await readFile('../assets/asset_manifest.json'));
const files=new Set(['asset_manifest.json',...Object.values(props),...skies.flat(),...sheetNames.map(k=>manifest.sheets[k].path),...catalog.slice(0,5).flatMap((items,c)=>items.map(id=>layerPath(c,id)))]);
for(const name of await readdir('../assets/GandalfHardcore Archer'))if(/\.png$|^READ ME\.txt$/i.test(name))files.add('GandalfHardcore Archer/'+name);
for(const group of Object.values(manifest.audio))for(const path of Object.values(group))files.add(path);
for(const folder of ['fonts','GandalfHardcore 41x Hats','GandalfHardcore Pet companion','GandalfHardcore character effects','GandalfHardcore Emojis and Icons']){
 for(const path of await readdir('../assets/'+folder,{recursive:true}))if(/\.(png|ttf|txt)$/i.test(path))files.add(folder+'/'+path);
}
await Promise.all([...files].map(async path=>{const dest='public/assets/'+path;await mkdir(dirname(dest),{recursive:true});await copyFile('../assets/'+path,dest);}));
await copyFile('manifest.json','public/manifest.json');
