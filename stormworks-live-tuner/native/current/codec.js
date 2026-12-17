class TextDecoder {
  decode(value){const s=decodeUTF8(value);if(typeof s!=='string')throw Error('utf8');return s}
}
class TextEncoder {
  encode(s){
    const encoded=encodeURIComponent(s),out=[];
    for(let i=0;i<encoded.length;i++){
      if(encoded[i]==='%'){out.push(parseInt(encoded.slice(i+1,i+3),16));i+=2}
      else out.push(encoded.charCodeAt(i));
    }
    return Uint8Array.from(out);
  }
}
const structuredClone=x=>JSON.parse(JSON.stringify(x));
