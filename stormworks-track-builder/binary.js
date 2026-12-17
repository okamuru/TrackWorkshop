// Browser-only Component MOD container. Matches the installed native compiler.
export const utf8 = new TextEncoder();
export function concat(parts) {const out=new Uint8Array(parts.reduce((n,p)=>n+p.length,0));let at=0;for(const p of parts){out.set(p,at);at+=p.length;}return out;}
function uint(value,n){const b=new Uint8Array(n);new DataView(b.buffer)[n===2?'setUint16':'setUint32'](0,value,true);return b;}
export function packComponent(xml,assets){
 const entries=Object.entries(assets);if(entries.length>65535)throw Error('Too many assets');
 const payload=concat([utf8.encode(xml),Uint8Array.of(0),uint(entries.length,2),...entries.flatMap(([name,data])=>{
  if(!name||name.includes('\0'))throw Error('Invalid asset name');
  return [utf8.encode(name),Uint8Array.of(0),uint(data.length,4),data];
 }),Uint8Array.of(0)]);return concat([uint(payload.length,4),payload]);
}
export function unpackComponent(bytes){
 const b=bytes instanceof Uint8Array?bytes:new Uint8Array(bytes),v=new DataView(b.buffer,b.byteOffset,b.byteLength);let p=4;
 if(b.length<8||v.getUint32(0,true)!==b.length-4)throw Error('Invalid component size');
 function string(){const end=b.indexOf(0,p);if(end<0)throw Error('Unterminated string');const s=new TextDecoder().decode(b.subarray(p,end));p=end+1;return s;}
 const xml=string();if(!xml.includes('<definition'))throw Error('Not a compiled definition');
 const count=v.getUint16(p,true);p+=2;const assets={};
 for(let i=0;i<count;i++){const name=string();const n=v.getUint32(p,true);p+=4;if(p+n>b.length)throw Error('Truncated asset');assets[name]=b.slice(p,p+n);p+=n;}
 if(p!==b.length-1||b[p]!==0)throw Error('Unexpected component trailer');return {xml,assets};
}
// MD5 is the game's content identifier, not a security primitive.
export function componentId(bytes){
 const data=bytes.subarray(4),len=Math.ceil((data.length+9)/64)*64,b=new Uint8Array(len);b.set(data);b[data.length]=128;
 const dv=new DataView(b.buffer);dv.setUint32(len-8,(data.length*8)>>>0,true);dv.setUint32(len-4,Math.floor(data.length/536870912),true);
 let state=[0x67452301,0xefcdab89,0x98badcfe,0x10325476];const shifts=[7,12,17,22,5,9,14,20,4,11,16,23,6,10,15,21];
 for(let at=0;at<len;at+=64){let [a,cB,cC,d]=state;
  for(let i=0;i<64;i++){let f,g;if(i<16){f=(cB&cC)|(~cB&d);g=i;}else if(i<32){f=(d&cB)|(~d&cC);g=(5*i+1)%16;}else if(i<48){f=cB^cC^d;g=(3*i+5)%16;}else{f=cC^(cB|~d);g=7*i%16;}
   const x=(a+f+Math.floor(Math.abs(Math.sin(i+1))*4294967296)+dv.getUint32(at+g*4,true))|0,s=shifts[4*Math.floor(i/16)+i%4];a=d;d=cC;cC=cB;cB=(cB+((x<<s)|(x>>>(32-s))))|0;
  }state=state.map((v,i)=>(v+[a,cB,cC,d][i])|0);
 }return state.flatMap(v=>[0,8,16,24].map(s=>((v>>>s)&255).toString(16).padStart(2,'0'))).join('');
}
export function zipFiles(files){
 const table=Array.from({length:256},(_,n)=>{for(let i=0;i<8;i++)n=n&1?0xedb88320^(n>>>1):n>>>1;return n>>>0;});
 const local=[],central=[];let offset=0;
 for(const [name,value] of Object.entries(files)){
  const data=typeof value==='string'?utf8.encode(value):value,n=utf8.encode(name);let crc=0xffffffff;for(const c of data)crc=table[(crc^c)&255]^(crc>>>8);crc=(crc^0xffffffff)>>>0;
  const common=[uint(0x800,2),uint(0,2),uint(0,2),uint(33,2),uint(crc,4),uint(data.length,4),uint(data.length,4),uint(n.length,2),uint(0,2)];
  const l=concat([uint(0x04034b50,4),uint(20,2),...common,n,data]);local.push(l);
  central.push(concat([uint(0x02014b50,4),uint(20,2),uint(20,2),...common,uint(0,2),uint(0,2),uint(0,2),uint(0,4),uint(offset,4),n]));offset+=l.length;
 }const cd=concat(central);return concat([...local,cd,uint(0x06054b50,4),uint(0,2),uint(0,2),uint(central.length,2),uint(central.length,2),uint(cd.length,4),uint(offset,4),uint(0,2)]);
}
