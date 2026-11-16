// Deterministic export from original editable SVG. No game files are accessed.
const fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
let sharp;try{sharp=require('sharp');}catch{sharp=require(path.resolve(process.execPath,'../../node_modules/sharp'));}
(async()=>{
 const source=path.join(__dirname,'launcher-icon.svg'),sizes=[16,24,32,48,64,128,256];
 const frames=[];
 for(const size of [...sizes,512,1024]){
  const png=await sharp(source,{density:192}).resize(size,size).png().toBuffer();
  fs.writeFileSync(path.join(__dirname,`launcher-icon-${size}.png`),png);
  if(sizes.includes(size))frames.push({size,png});
 }
 const header=Buffer.alloc(6+16*frames.length);header.writeUInt16LE(1,2);header.writeUInt16LE(frames.length,4);
 let offset=header.length;
 frames.forEach(({size,png},i)=>{const p=6+i*16;header[p]=header[p+1]=size===256?0:size;header.writeUInt16LE(1,p+4);header.writeUInt16LE(32,p+6);header.writeUInt32LE(png.length,p+8);header.writeUInt32LE(offset,p+12);offset+=png.length;});
 const ico=Buffer.concat([header,...frames.map(f=>f.png)]);fs.writeFileSync(path.join(__dirname,'launcher-icon.ico'),ico);
 assert.equal(ico.readUInt16LE(4),sizes.length);
 for(let i=0;i<frames.length;i++){const p=6+i*16,len=ico.readUInt32LE(p+8),start=ico.readUInt32LE(p+12);const info=await sharp(ico.subarray(start,start+len)).metadata();assert.equal(info.width,sizes[i]);assert.equal(info.height,sizes[i]);assert.equal(info.hasAlpha,true);}
 console.log('PASS: 7 validated RGBA ICO frames (16–256 px), 9 PNGs (16–1024 px), editable SVG.');
})().catch(e=>{console.error(e);process.exitCode=1;});
