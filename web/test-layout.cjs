// SPDX-License-Identifier: MIT
const {chromium}=require('playwright');
const http=require('node:http'),fs=require('node:fs'),path=require('node:path'),assert=require('node:assert/strict');
const root=path.resolve(process.argv[2]);
const server=http.createServer((req,res)=>{const file=path.resolve(root,'.'+decodeURIComponent(req.url.split('?')[0]));if(!file.startsWith(root+path.sep)){res.writeHead(403).end();return;}fs.readFile(file,(error,bytes)=>{if(error){res.writeHead(404).end();return;}res.setHeader('Content-Type',file.endsWith('.css')?'text/css':file.endsWith('.js')?'text/javascript':file.endsWith('.wasm')?'application/wasm':file.endsWith('.html')?'text/html':'application/json');res.end(bytes);});});
(async()=>{
 await new Promise(resolve=>server.listen(0,'127.0.0.1',resolve));
 const browser=await chromium.launch({executablePath:process.env.CHROME_PATH||undefined,args:['--no-sandbox','--autoplay-policy=no-user-gesture-required','--use-gl=angle','--use-angle=swiftshader','--enable-unsafe-swiftshader']});
 try{
  const page=await browser.newPage({viewport:{width:1280,height:1100}}),errors=[];page.on('pageerror',e=>errors.push(e.message));
  // Observe the actual output on the audio thread. A slow WebGL frame can
  // outlast the entire strike, so a timer reading an analyser loses events.
  await page.addInitScript(()=>{
   const NativeNode=AudioWorkletNode;
   window.AudioWorkletNode=class extends NativeNode{
    constructor(...args){super(...args);window.testNode=this;}
   };
   window.watchDraftAudio=async()=>{
    const node=window.testNode;
    const source=`
     registerProcessor('draft-meter',class extends AudioWorkletProcessor {
      constructor(){
       super();
       this.port.onmessage=event=>{this.pending=event.data;};
      }
      process(inputs){
       if(!this.pending)return true;
       for(const channel of inputs[0])for(const sample of channel){
        if(Math.abs(sample)>1e-4){
         this.port.postMessage(this.pending);
         this.pending=0;
         return true;
        }
       }
       return true;
      }
     });`;
    const url=URL.createObjectURL(new Blob([source],{type:'text/javascript'}));
    try{await node.context.audioWorklet.addModule(url);}finally{URL.revokeObjectURL(url);}
    const meter=new NativeNode(node.context,'draft-meter',{numberOfOutputs:0});
    node.connect(meter);
    window.draftPreviews=[];
    window.audibleDrafts=[];
    meter.port.onmessage=event=>window.audibleDrafts.push(event.data);
    const send=node.editorRequest.bind(node);
    node.editorRequest=(method,payload)=>{
     if(method==='state'&&payload.key==='executionPreview'){
      meter.port.postMessage(window.draftPreviews.push(payload.value));
     }
     return send(method,payload);
    };
   };
  });
  await page.goto(`http://127.0.0.1:${server.address().port}/index.html`);await page.locator('#start').click();await page.waitForFunction(()=>document.querySelector('#status').textContent==='Ready',null,{timeout:60000});
  // Fresh host metadata and engine state agree; a saved elevation of zero
  // remains authored rather than being mistaken for an unset default.
  await page.evaluate(async()=>{const node=window.testNode,meta=await node.editorRequest('presentation'),info=await node.getParameterInfo(),initial=await node.getState();const ids=[1,2].map(n=>Object.keys(meta).find(id=>meta[id].symbol===`pickup_${n}_el`));for(let i=0;i<2;i++){if(info[ids[i]].defaultValue!==65)throw Error('Wrong fresh microphone default');}const id=ids[0],set=value=>node.setParameterValues({[id]:{id,value,normalized:false}});await set(0);const stored=await node.getState();await set(65);await node.setState(stored);if((await node.getParameterValues(false))[id].value!==0)throw Error('Saved zero microphone elevation changed');await node.setState(initial);});
  await page.selectOption('#view','html');await page.locator('.knob input').first().waitFor();
  const slot=part=>page.locator(`.slot-strip .slot-card[data-slot="${part}"]`);
  assert.equal(await page.locator('.slot-card').count(),2);assert.deepEqual(await page.locator('.slot-card .slot-name').allTextContents(),['SOL 1','SOL 1']);
  assert.equal(await page.locator('.add-drum').isVisible(),false);assert.equal(await page.locator('.remove-drum').isVisible(),false);
  await page.evaluate(async()=>{const node=window.testNode,meta=await node.editorRequest('presentation'),id=Object.keys(meta).find(id=>meta[id].symbol==='drum2_profile');await node.setParameterValues({[id]:{id,value:1,normalized:false}});});
  await page.waitForFunction(()=>document.querySelector('.slot-card[data-slot="1"]').title==='Aspire Oak');assert.equal(await slot(1).locator('.slot-name').textContent(),'ASP OAK');assert.equal(await slot(0).getAttribute('title'),'Sol de Cuba 1');
  await page.evaluate(async()=>{const node=window.testNode,meta=await node.editorRequest('presentation'),id=Object.keys(meta).find(id=>meta[id].symbol==='drum2_profile');await node.setParameterValues({[id]:{id,value:0,normalized:false}});});await page.waitForFunction(()=>document.querySelector('.slot-card[data-slot="1"]').title==='Studio II');
  for(const command of ['vibration','hands']){const button=page.locator(`[data-command="${command}"]`);assert.equal(await button.getAttribute('aria-pressed'),'true');await button.click();assert.equal(await button.getAttribute('aria-pressed'),'false');await button.click();}
  const tab=name=>page.locator('.instrument-tabs').getByRole('button',{name,exact:true});
  await tab('Studio').click();await page.getByRole('tab',{name:'Bodies',exact:true}).waitFor();
  await tab('Player').click();assert(await page.getByLabel('Player style',{exact:true}).isVisible());
  await tab('Inspect').click();await page.waitForFunction(()=>document.querySelectorAll('.mode-lines path').length>0);
  const spectrum=page.getByRole('button',{name:'Spectrum',exact:true});if(await spectrum.getAttribute('aria-pressed')!=='true')await spectrum.click();
  await page.evaluate(()=>window.testNode.scheduleEvents({type:'wam-midi',data:{bytes:[144,36,120]}}));await page.waitForFunction(()=>Number(document.querySelector('.studio-spectrum').dataset.level)>0);
  await tab('Microphones').click();await page.getByRole('button',{name:'Mic B',exact:true}).click();await page.getByLabel('Mic B model',{exact:true}).selectOption('1');assert.equal(await page.getByLabel('Mic B pattern',{exact:true}).inputValue(),'0');assert.equal(await page.locator('.recording-polar').getAttribute('data-enabled'),'false');await page.getByLabel('Mic B pattern',{exact:true}).selectOption('1');await page.waitForFunction(()=>document.querySelector('.recording-polar')?.dataset.enabled==='true');
  const polar=await page.locator('.polar-positive').getAttribute('d');assert(polar.length>100);await page.getByLabel('Mic B pattern',{exact:true}).selectOption('2');await page.waitForFunction(old=>document.querySelector('.polar-positive')?.getAttribute('d')!==old,polar);
  await tab('Library').click();await page.getByRole('button',{name:'Save kit',exact:true}).click();await page.waitForFunction(()=>document.querySelector('.work-status').textContent==='Kit saved');
  await tab('Steps').click();assert.equal(await page.locator('[data-cell]').count(),32);
  await tab('MIDI').click();assert(await page.getByRole('button',{name:'Learn controller',exact:true}).isVisible());
  await page.getByRole('button',{name:'Record surface MIDI',exact:true}).click();await page.locator('.aim-panel .surface-audition').click();
  const [take]=await Promise.all([page.waitForEvent('download'),page.getByRole('button',{name:'Finish surface MIDI',exact:true}).click()]);assert.equal(take.suggestedFilename(),'dueto-surface.mid');assert.equal(fs.readFileSync(await take.path()).subarray(0,4).toString(),'MThd');
  await tab('All').click();for(const query of ['Slap delay','Execution data','Hand gesture','Room send']){await page.getByRole('searchbox').fill(query);assert.equal(await page.locator('.controls-panel .knob').count(),0);}await page.getByRole('searchbox').fill('');
  if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'Dueto-surfaces-desktop.png'),fullPage:true});}
  await slot(1).click();await page.locator('.focus-drum').click();await page.getByRole('button',{name:'Reset camera',exact:true}).click();
  if(process.env.SCREENSHOT_DIR)await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'Dueto-macho-focus.png'),fullPage:true});
  await page.locator('.focus-drum').click();await slot(0).click();await page.getByRole('button',{name:'Reset camera',exact:true}).click();
  const modal=page.locator('.execution-editor'),field=name=>modal.getByRole('spinbutton',{name:name+' value',exact:true});
  const open=async note=>{await page.locator(`.piano button[data-midi="${note}"]`).click({modifiers:['Control']});await modal.waitFor({state:'visible'});};
  const change=async(name,v)=>{await field(name).fill(String(v));await field(name).press('Enter');};
  const saved=()=>page.evaluate(async()=>{const meta=await window.testNode.editorRequest('presentation'),values=await window.testNode.getParameterValues(false);return Object.fromEntries(Object.entries(values).filter(([id])=>meta[id]?.symbol.startsWith('execution_')));});
  const dice=await page.locator('.drum-dice-buttons').boundingBox(),knobs=await page.locator('.controls-panel').boundingBox();
  assert(Math.abs(dice.x+dice.width-knobs.x-knobs.width)<1);
  await page.getByRole('button',{name:'Randomize drum',exact:true}).click();
  await page.getByRole('button',{name:'Randomize all drums (±20%)',exact:true}).click();
  const original=await saved();await open(36);assert.equal(await field('Palm contact').inputValue(),'20');
  await modal.locator('.audition').evaluate(button=>{window.spaceHits=0;button.addEventListener('click',()=>window.spaceHits++);});
  await page.keyboard.down('Space');await page.keyboard.down('Space');await page.keyboard.up('Space');
  assert.equal(await page.evaluate(()=>window.spaceHits),1);
  assert.deepEqual(await saved(),original);
  assert.deepEqual(await modal.locator('.surface-selectors [data-surface]').allTextContents(),['S1','S2','S3']);await modal.locator('[data-surface="1"]').click();assert.equal((await modal.locator('.surface-outline').getAttribute('d')).match(/A/g)?.length,4);await modal.locator('[data-surface="2"]').click();assert.equal((await modal.locator('.surface-outline').getAttribute('d')).includes('A'),false);await modal.locator('[data-surface="0"]').click();
  await change('Palm contact',80);await modal.locator('.part').selectOption('1');assert.equal(await field('Palm contact').inputValue(),'80');
  assert.equal(await modal.locator('.part option').count(),2);assert.deepEqual(await saved(),original);
  // Scene playback must dispatch the unsaved Macho draft, even while the main
  // panel still selects Hembra. Observe the real state message and audio node.
  await change('Hand angle',54);
  await page.evaluate(()=>window.watchDraftAudio());
  await modal.locator('.scene').click();await page.locator('.execution-scene-bar').waitFor({state:'visible'});
  const focus=page.locator('.focus-drum');if(await focus.getAttribute('aria-pressed')!=='true')await focus.click();
  const stage=page.locator('.stage-canvas');await stage.scrollIntoViewIfNeeded();const stageBox=await stage.boundingBox();
  await page.mouse.click(stageBox.x+stageBox.width*.5,stageBox.y+stageBox.height*.5);
  for(let y=.2;y<.9&&await page.evaluate(()=>window.draftPreviews.length===0);y+=.08)for(let x=.18;x<.9&&await page.evaluate(()=>window.draftPreviews.length===0);x+=.08)await page.mouse.click(stageBox.x+x*stageBox.width,stageBox.y+y*stageBox.height);
  const sent=await page.evaluate(()=>window.draftPreviews);assert.equal(sent.length,1);const draftPayload=sent[0].split(' ').map(Number);assert.equal(draftPayload[0],1);assert.equal(draftPayload[14],54);
  await page.waitForFunction(()=>window.audibleDrafts.includes(1));
  assert.deepEqual(await saved(),original);
  await page.mouse.move(stageBox.x+stageBox.width*.5,stageBox.y+stageBox.height*.5);await page.mouse.down({button:'middle'});await page.mouse.move(stageBox.x+stageBox.width*.6,stageBox.y+stageBox.height*.5);await page.mouse.up({button:'middle'});await page.mouse.wheel(0,-100);assert.equal(await page.evaluate(()=>window.draftPreviews.length),1);
  await page.getByRole('button',{name:'Return to profile editor',exact:true}).click();await modal.waitFor({state:'visible'});
  const outline=await modal.locator('.surface-outline').getAttribute('d');await modal.locator('.surface-physical').click();assert.notEqual(await modal.locator('.surface-outline').getAttribute('d'),outline);assert.deepEqual(await saved(),original);await modal.locator('.surface-physical').click();
  // A 3D pick may leave the draft on any surface. The center of a rim
  // is empty. The same pointer position on the head must sound the draft.
  const map=modal.locator('.surface-map');
  await modal.locator('[data-surface="1"]').click();
  await map.click({button:'right'});
  assert.equal(await page.evaluate(()=>window.draftPreviews.length),1,'the rim hole must stay silent');
  await modal.locator('[data-surface="0"]').click();
  await map.click({button:'right'});
  const mapPreviews=await page.evaluate(()=>window.draftPreviews);
  assert.equal(mapPreviews.length,2,'one new preview from the head');
  assert.equal(Number(mapPreviews[1].split(' ')[0]),1,'audition the assigned Macho');
  await page.waitForFunction(()=>window.audibleDrafts.includes(2));
  assert.deepEqual(await saved(),original);
  await modal.locator('footer .cancel').click();
  await open(36);await change('Palm contact',65);await modal.locator('.save').click();await modal.waitFor({state:'hidden'});await open(48);assert.equal(await field('Palm contact').inputValue(),'65');await modal.locator('footer .cancel').click();
  await open(48);await modal.locator('.profile-mode').click();await modal.locator('.name').fill('Bongo practice');await modal.locator('.layout-mode').click();await modal.locator('.layout-name').fill('Practice');await change('Grip amount',85);await modal.getByRole('checkbox',{name:'Close hand',exact:true}).check();const beforeCurve=await modal.locator('.envelope-line').getAttribute('d');await change('Closing time',100);assert.notEqual(await modal.locator('.envelope-line').getAttribute('d'),beforeCurve);
  const graph=await modal.locator('.envelope-line').getAttribute('d');assert(graph.length>300&&!graph.includes('NaN'));
  await modal.locator('.save').click();await modal.waitFor({state:'hidden'});await open(48);assert.equal(await modal.locator('.profile option:checked').textContent(),'Bongo practice');assert.equal(await modal.locator('.layout option:checked').textContent(),'Practice');
  const copied=await saved();await modal.locator('.profile-mode').click();await modal.locator('.name').fill('Bongo practice');await modal.locator('.save').click();assert.match(await modal.locator('.error').textContent(),/already exists/);assert.deepEqual(await saved(),copied);
  await page.setViewportSize({width:390,height:844});await page.waitForTimeout(100);const bounds=await modal.boundingBox();assert(bounds.width<=390&&bounds.x>=0);assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));
  if(process.env.SCREENSHOT_DIR){fs.mkdirSync(process.env.SCREENSHOT_DIR,{recursive:true});await page.screenshot({path:path.join(process.env.SCREENSHOT_DIR,'Dueto-profile-phone.png')});}
  await modal.locator('footer .cancel').click();
  const recalled=await saved();await page.evaluate(async()=>{const state=await window.testNode.getState();await window.testNode.setState(state);});assert.deepEqual(await saved(),recalled);
  const touchKey=page.locator('.piano button[data-midi="36"]');await touchKey.scrollIntoViewIfNeeded();const keyBox=await touchKey.boundingBox(),cdp=await page.context().newCDPSession(page);await cdp.send('Input.dispatchTouchEvent',{type:'touchStart',touchPoints:[{x:keyBox.x+keyBox.width/2,y:keyBox.y+keyBox.height*.8}]});await page.waitForTimeout(650);await modal.waitFor({state:'visible'});await cdp.send('Input.dispatchTouchEvent',{type:'touchEnd',touchPoints:[]});await modal.locator('footer .cancel').click();assert.equal(await page.locator('.piano .held').count(),0);
  await page.setViewportSize({width:844,height:390});await page.waitForTimeout(100);assert(await page.evaluate(()=>document.documentElement.scrollWidth<=innerWidth+1));
  await page.selectOption('#view','native');await page.waitForTimeout(200);assert.equal(errors.length,0,errors.join('\n'));
  console.log('Dueto real browser: two bongos, panels, drafts, copies, audio and mobile layouts passed');
 }finally{await browser.close();await new Promise(resolve=>server.close(resolve));}
})().catch(error=>{console.error(error);process.exitCode=1;});
