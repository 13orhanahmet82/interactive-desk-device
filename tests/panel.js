// Node 18+. Exercise the actual inline script with a small DOM and serial double.
const fs = require('node:fs');
const vm = require('node:vm');
const assert = require('node:assert/strict');
const html = fs.readFileSync('DeskBuddy.html','utf8');
const elements = {}, noop=()=>{};
const context = new Proxy({}, {get:()=>noop});
for (const [,id] of html.matchAll(/ id="(\w+)"/g)) {
  elements[id]={style:{},classList:{toggle:noop},setAttribute:noop,
    clientWidth:400,clientHeight:220,getContext:()=>context};
}
let csv;
const sandbox={document:{body:{style:{setProperty:noop}},getElementById:id=>elements[id],
  createElement:()=>({click:noop})}, window:{},setInterval:noop,setTimeout:noop,TextDecoder,
  URL:{createObjectURL:blob=>{csv=blob}},Blob,navigator:{serial:{
    requestPort:async()=>({open:async options=>assert.equal(options.baudRate,9600),close:async()=>{},
      readable:new ReadableStream({start(c){
        for(const str of ['junk\nDB1,500,1740,3','00,F\r\nDB1,600,0,0,X\nDB1,700,290,50,N\nDB1,1,0,20,F\n'])
          c.enqueue(new TextEncoder().encode(str));
        c.close();
      }})})
  }}};
vm.createContext(sandbox);
const run=code=>vm.runInContext(code,sandbox);
run(html.split('<script>')[1].split('</script>')[0]);
async function check(){
  elements.test.onclick();
  assert.equal(elements.changes.textContent,0);
  elements.export.onclick();
  const actual=(await csv.text()).trim().split('\n').slice(1);
  const expected=fs.readFileSync('tests/jitter.csv','utf8').trim().split('\n').slice(1);
  assert.equal(actual.length,20);
  expected.forEach((s,i)=>{
    const [,us,,mm,,zone]=s.split(',');
    assert.equal(actual[i],['simulation',i*100,us,mm,zone].join(','));
  });
  elements.loss.onclick();
  assert.equal(elements.reading.textContent,'—');
  elements.reset.onclick();
  assert.equal(elements.reading.textContent,'20.0');
  await elements.link.onclick();
  assert.equal(run('rows.length'),3);
  assert.equal(elements.reading.textContent,'5.0');
  elements.export.onclick();
  assert.match(await csv.text(),/serial,700,290,50,N/);
  elements.sweep.onclick();run('step()');
  assert.equal(run('rows.length'),1);
  console.log('PASS dashboard simulation, CSV parity, split serial lines & disconnect');
}
check().catch(e=>{console.error(e);process.exitCode=1});
