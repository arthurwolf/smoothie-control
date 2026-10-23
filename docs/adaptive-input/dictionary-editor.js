/* Chapter 10 only. Keep the published chapter 8 fixture unchanged. */
(() => {
'use strict';
const data=window.ExpandedDictionaryData;
function load_model(){
 return {version:data.manifest.version,count:data.manifest.editor_words,entries:data.words.split(' ').map(word=>({word,weight:data.weights[word]||1}))};
}
const original_keyboard=window.AdvancedInput.Demo.prototype.keyboard;
window.AdvancedInput.Demo.prototype.keyboard=function(){
 if(this.root.dataset.dictionary==='expanded'&&this.kind!=='wifi'&&this.state.text_model?.version!==data.manifest.version)this.state.text_model=load_model();
 const result=original_keyboard.call(this);
 if(this.root.dataset.dictionary==='expanded'&&this.kind!=='wifi')this.help.title='Licensed Hunspell English vocabulary plus retained editorial common-word and technical weights. Counts are word forms, not RAM bytes.';
 return result;
};
window.ExpandedDictionary=Object.freeze({load_model,manifest:data.manifest});
})();
