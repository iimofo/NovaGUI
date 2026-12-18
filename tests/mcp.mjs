import {spawn} from 'node:child_process';
import {createInterface} from 'node:readline';
import {writeFileSync} from 'node:fs';
import assert from 'node:assert/strict';
import {setTimeout as sleep} from 'node:timers/promises';
const [serverPath,galleryPath,mode='direct',capture]=process.argv.slice(2);
const codex=mode==='codex';
const server=spawn(serverPath,codex?['app-server']:[],{stdio:['pipe','pipe','pipe'],windowsHide:true});
server.stderr.on('data',chunk=>{for(const line of String(chunk).split('\n'))if(/novagui\b/i.test(line)&&/mcp/i.test(line))console.error(line.slice(-320));});
let id=0,threadId,app,gallery;
const pending=new Map();
const send=o=>server.stdin.write(JSON.stringify({jsonrpc:'2.0',...o})+'\n');
createInterface({input:server.stdout}).on('line',line=>{
 const m=JSON.parse(line);
 if(m.method){if(m.id!=null)send({id:m.id,error:{code:-32601,message:'Unsupported'}});return;}
 if(pending.has(m.id)){pending.get(m.id)(m);pending.delete(m.id);}
 else if(!codex)throw Error('Unsolicited response '+m.id);
});
function call(method,params={},raw=false){
 return new Promise((resolve,reject)=>{
 const key=++id;const timer=setTimeout(()=>reject(Error('timeout '+method)),codex?30000:6000);
 pending.set(key,m=>{clearTimeout(timer);if(m.error&&!raw)reject(Error(JSON.stringify(m.error)));else resolve(raw?m:m.result);});
 send({method,id:key,params});
 });
}
const clientInfo={name:'nova-regression',version:'1.0'};
const meta={'io.modelcontextprotocol/protocolVersion':'2026-07-28','io.modelcontextprotocol/clientCapabilities':{},'io.modelcontextprotocol/clientInfo':clientInfo};
const latencies=[];
async function tool(name,args={},error=false){
 const parameters=name==='list_applications'?{}:{app,...args};
 const start=performance.now();
 const r=codex?await call('mcpServer/tool/call',{server:'novagui',threadId,tool:name,arguments:parameters}):await call('tools/call',{name,arguments:parameters});
 const data=r.structuredContent??JSON.parse(r.content.find(c=>c.type==='text').text);
 if(codex)console.log(name,JSON.stringify(parameters),JSON.stringify(data.nodes?data.nodes.slice(0,2).map(n=>[n.name,n.id]):data).slice(0,230));
 if(name==='get_render_stats')latencies.push(performance.now()-start);
 assert.equal(Boolean(r.isError),error,name+' '+JSON.stringify(data).slice(0,140));
 if(data.png)throw Error('PNG in structured data');
 if(capture&&name==='capture_frame'&&!error)writeFileSync(capture,Buffer.from(r.content.find(c=>c.type==='image').data,'base64'));
 return data;
}
async function launch(flag){
 gallery=spawn(galleryPath,process.env.NOVA_INSPECTOR?[flag,'--inspector']:[flag],{windowsHide:true,stdio:'ignore'});
 for(let j=0;j<60;j++){
 await sleep(100);
 const apps=(await tool('list_applications')).applications;
 app=apps.find(k=>k.startsWith(gallery.pid+'-'));if(app){await sleep(150);return;}
 if(gallery.exitCode!==null)throw Error('Gallery exited '+gallery.exitCode);}
 throw Error('Gallery not discovered');
}
async function stop(){
 if(gallery&&gallery.exitCode===null){gallery.kill();await new Promise(resolve=>gallery.once('exit',resolve));}gallery=null;
}
const find=async name=>{
 const r=await tool('find_widget',{query:name});
 const node=r.nodes.find(n=>n.name===name&&n.visible&&!n.blocked);
 assert.ok(node,'missing '+name+' '+JSON.stringify(r.nodes).slice(0,180));return node.id;
};
async function click(name){return tool('click_widget',{id:await find(name)});}
try{
 if(codex){
 await call('initialize',{clientInfo,capabilities:{experimentalApi:true}});send({method:'initialized'});
 const thread=await call('thread/start',{ephemeral:true,cwd:process.cwd(),approvalPolicy:'never',sandbox:'read-only'});
 threadId=thread.thread.id;
 await sleep(1500);const list=await call('mcpServerStatus/list',{threadId,serverName:'novagui',detail:'toolsAndAuthOnly'});
 const status=list.data.find(v=>v.name==='novagui');
 assert.ok(status,'missing registered server');
 console.log('Codex discovered',Object.keys(status.tools).length,'tools');assert.equal(Object.keys(status.tools).length,16);
 }else{
 assert.equal((await call('tools/list',{},true)).error.code,-32600);
 assert.equal((await call('server/discover',{_meta:{...meta,'io.modelcontextprotocol/protocolVersion':'wrong'}},true)).error.code,-32022);
 const discovery=await call('server/discover',{_meta:meta});assert.equal(discovery.resultType,'complete');assert.equal(discovery.cacheScope,'private');
 assert.equal((await call('tools/list',{_meta:meta})).tools.length,16);
 const r=await call('initialize',{protocolVersion:'2025-11-25',clientInfo,capabilities:{}});
 assert.equal(r.protocolVersion,'2025-11-25');
 send({method:'notifications/initialized'});
 assert.equal((await call('tools/list')).tools.length,16);
 assert.equal((await call('invalid',{},true)).error.code,-32601);
 for(let [name,args] of [['execute',{}],['click_widget',{id:1}],['inspect_theme',{app:'foo',path:'bad'}],['type_text',{app:'a',id:'2',text:'a'.repeat(4097)}]]){
 assert.equal((await call('tools/call',{name,arguments:args},true)).error.code,-32602);}
 await tool('get_widget_tree',{app:'../invalid'},true);
 gallery=spawn(galleryPath,[],{windowsHide:true,stdio:'ignore'});
 await sleep(900);
 assert.equal(gallery.exitCode,null);
 assert(!(await tool('list_applications')).applications.some(k=>k.startsWith(gallery.pid+'-')));
 await stop();
 await launch('--mcp-readonly');
 const cancelled=++id;
 send({id:cancelled,method:'tools/call',params:{name:'get_widget_tree',arguments:{app}}});
 send({method:'notifications/cancelled',params:{requestId:cancelled}});
 await sleep(120);
 await call('ping');

 await tool('click_widget',{id:await find('Theme')},true);
 await tool('set_theme_token',{token:'radius',amount:8},true);
 await stop();
 }
 await launch('--mcp-interactive');
 const tree=await tool('get_widget_tree');assert(tree.nodes.length>15);
 assert.equal((await tool('inspect_accessibility')).duplicates,0);
 const theme=await find('Theme');await tool('inspect_layout',{id:theme});
 const locked=await find('Locked');
 const background=await find('Data table');
 await tool('click_widget',{id:theme});
 await tool('click_widget',{id:background},true);
 await click('Dark');
 assert((await tool('inspect_theme'))['canvas.r']<.2);
 await click('Theme');await click('Light');assert((await tool('inspect_theme'))['canvas.r']>.8);
 await tool('click_widget',{id:locked},true);
 await click('Data table');await click('Region');
 assert.equal((await tool('inspect_widget',{id:await find('Region')})).value,'ascending');
 const row=(await tool('find_widget',{query:'row'})).nodes.find(n=>n.role==='row');
 await tool('click_widget',{id:row.id});
 assert((await tool('run_ui_test',{id:row.id,expect:'selected'})).passed);
 await tool('scroll_container',{id:(await tool('find_widget',{query:'table'})).nodes.find(n=>n.role==='table').id,delta:96});
 await click('Feedback');const controls=await find('Controls');await click('Confirmation');
 await tool('click_widget',{id:controls},true);await click('Cancel');
 await click('Controls');
 await tool('get_render_stats');await tool('capture_frame');
 if(!codex){
 await tool('set_theme_token',{token:'radius',amount:8});assert.equal((await tool('inspect_theme')).radius,8);
 await tool('set_theme_token',{token:'unknown',amount:8},true);
 await tool('set_widget_value',{id:await find('Volume'),value:.25});
 await click('Text & pickers');
 const secret=(await tool('find_widget',{query:'password'})).nodes.find(n=>n.role==='password');assert(secret&&!('value'in secret));
 await tool('type_text',{id:secret.id,text:'protected'},true);await tool('capture_frame',{},true);
 const field=await find('Search');await tool('focus_widget',{id:field});await tool('type_text',{id:field,text:'test'});
 assert.equal((await tool('inspect_widget',{id:field})).value,'test');
 for(let i=0;i<40;i++)await tool('get_render_stats');
 latencies.sort((a,b)=>a-b);
 console.log('stats round-trip samples',latencies.length,'median',latencies[20].toFixed(2),'p95',latencies[39].toFixed(2),'ms');
 }
 console.log('PASS',mode);
}finally{await stop();server.stdin.end();server.kill();}
