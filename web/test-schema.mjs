// SPDX-License-Identifier: MIT
import fs from 'node:fs';
import path from 'node:path';
import {pathToFileURL} from 'node:url';
import assert from 'node:assert/strict';
const root=path.resolve(process.argv[2]);
const {default:create}=await import(pathToFileURL(path.join(root,'editor.js')));
let state,writes=0,previews=0,lastPreview;
const editor=await create({wasmBinary:fs.readFileSync(path.join(root,'editor.wasm')),onLayout:x=>state=x,onParameter(){writes++;},onPiano(){},onMidi(){},onState(key,value){if(key==='executionPreview'){previews++;lastPreview=value;}}});
editor._pulso_ui_init(1120,800,48000);
const refresh=()=>editor._pulso_ui_layout(1),action=(id,value=0,other=0)=>{editor._pulso_ui_action(id,value,other);refresh();};refresh();
assert.equal(state.count,2);assert(state.studio.modeMesh.rows.length>0&&state.recording.fields.model_a);
assert.deepEqual(state.slots,[{name:'Sol de Cuba 1',code:'SOL 1'},{name:'Sol de Cuba 1',code:'SOL 1'}]);
const cameraWrites=writes;assert.equal(state.camera.vibration,true);assert.equal(state.camera.hands,true);action(10);action(11);assert.equal(state.camera.vibration,false);assert.equal(state.camera.hands,false);action(10);action(11);assert.equal(writes,cameraWrites);
// Slot cards describe every current body, including a non-selected slot changed
// through host automation. Selection must never replace another card's title.
editor._pulso_ui_parameter(48,17);editor._pulso_ui_layout(0);assert.deepEqual(state.slots[1],{name:'Aspire Oak',code:'ASP OAK'});assert.equal(state.slots[0].name,'Sol de Cuba 1');editor._pulso_ui_parameter(48,16);editor._pulso_ui_layout(0);
assert(Math.abs(state.camera.zoom-.78)<1e-6);action(0,1);action(8);assert(Math.abs(state.camera.zoom-.85)<1e-6);action(13,1.1,1);action(14,.2,-.1);action(0,0);assert(Math.abs(state.camera.zoom-1.1)<1e-6&&Math.abs(state.camera.x-.2)<1e-6);action(8);action(9);assert(Math.abs(state.camera.zoom-.78)<1e-6);
assert.deepEqual(state.aim.surfaces.map(s=>s.shape),[1,2,0]);assert.equal(state.aim.surfaces[1].radialDirection,-1);action(15,25,12);action(16,45);action(17,1);assert.deepEqual([state.aim.spreadX,state.aim.spreadY,state.aim.rotation,state.aim.variationShape],[25,12,45,1]);
action(90,1);assert.equal(state.recording.polar.points.length,97);assert(Math.abs(state.recording.polar.capsule[1]+Math.cos(65*Math.PI/180))<1e-6);
editor._pulso_ui_parameter(Number(state.recording.fields.el.id),0);refresh();assert.equal(state.recording.polar.capsule[1],-1);editor._pulso_ui_parameter(Number(state.recording.fields.el.id),65);refresh();action(0,0);
action(20,36);assert.equal(state.key.specs.length,37);assert.equal(state.key.preview.points.length,121);assert.equal(state.key.specs[7].selector,9);
const before=writes;action(24,10,80);action(21,1,state.key.profile);assert.equal(state.key.values[10],80);assert.equal(writes,before);
assert.deepEqual(state.key.parts.map(part=>part.name),["Macho","Hembra"]);
action(30);assert.equal(writes,before);
action(20,-1);action(20,36);assert.equal(state.key.values[10],20);
action(37,127,127);assert(Math.hypot(...state.key.values.slice(0,2).map(v=>(v-64)/(v<64?64:63)))<=1.01);
action(20,-1);
for(let part=0;part<2;part++){
 action(20,36+12*part);action(24,12,54);action(31,1);action(13,1,1);
 assert.equal(state.key.sceneAudition,true);const count=previews,stored=writes;
 for(let y=150;y<510&&previews===count;y+=35)for(let x=50;x<610&&previews===count;x+=35){editor._pulso_ui_mouse(x,y,1,1,0);editor._pulso_ui_mouse(x,y,1,0,0);}
 refresh();assert.equal(previews,count+1,'3D click must audition '+part);const payload=lastPreview.split(' ').map(Number);assert.equal(payload[0],part);assert.equal(payload[2+12],54);assert.equal(writes,stored);action(20,-1);
}
action(90,2);assert.equal(state.work.cells.length,64);action(50,0);action(53,-6);assert.equal(state.work.cells[0].ms,-6);
editor._pulso_ui_destroy();console.log('Dueto native schema, family-specific controls, graphs, draft isolation and sequencer passed');
