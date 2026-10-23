(() => {
window.advanced_demos=Array.from(document.querySelectorAll('.advanced-demo'),root=>{
 const demo=new window.AdvancedInput.Demo(root);
 for(const selector of ['.av-position','.av-count'])root.querySelector(selector)?.addEventListener('change',()=>{demo.state.layout_page=0;demo.render();});
 return demo;
});
})();
