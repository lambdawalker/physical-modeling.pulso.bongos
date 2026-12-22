// SPDX-License-Identifier: MIT
import {mountExecutionEditor as mountShared} from './execution-editor.js';

export function mountExecutionEditor(root,view,releasePiano){
 const editor=mountShared(root,view,releasePiano);
 const dialog=root.querySelector('.execution-editor');
 const audition=dialog.querySelector('.audition');
 audition.title='Audition draft (Space)';
 function keydown(e){
  if(e.key!==' '||e.ctrlKey||e.altKey||e.metaKey||e.isComposing||e.defaultPrevented)return;
  if(!dialog.open&&root.querySelector('.execution-scene-bar').hidden)return;
  if(e.target.closest('input,textarea,select,[contenteditable=true]'))return;
  e.preventDefault();
  if(!e.repeat)audition.click();
 }
 document.addEventListener('keydown',keydown,true);
 return {receive:editor.receive,dispose(){
  document.removeEventListener('keydown',keydown,true);
  editor.dispose();
 }};
}
