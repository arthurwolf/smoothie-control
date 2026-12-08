import { chromium } from "/home/arthur/dev/smoothieware/smoothie-control/node_modules/.bun/playwright-core@1.64.0/node_modules/playwright-core/index.mjs";
import { pathToFileURL } from "node:url";

const document_url=pathToFileURL(import.meta.dir+"/../experiment.html").href;
const assets_url=new URL("experiment/",document_url).href;
const expected_models=3+(await Bun.file(import.meta.dir+"/models.json").json()).models.length;
const browser=await chromium.launch({executablePath:"/snap/bin/chromium",headless:true});
try {
 for(const width of [1280,390]){
  const page=await browser.newPage({viewport:{width,height:875}});
  const blocked:string[]=[];
  await page.route("**/*",async route=>{
   const target=route.request().url();
   if(target===document_url||target.startsWith(assets_url)) await route.continue();
   else {blocked.push(target);await route.abort();}
  });
  await page.goto(document_url);
  const has_scores=await page.locator("#adjudication").count()>0;
  const expected_screens=has_scores?40:20;
  if(has_scores){
   if(await page.locator(".scored-comment").count()!==493||await page.locator("#review-stats tbody tr").count()!==16) throw Error("Incomplete adjudication");
   if(await page.locator("main > details[open]").count()!==1) throw Error("Wrong default chapter state");
   await page.locator('nav[aria-label="Scored screenshots"] a[href="#review-stats"]').click();
   if(!page.url().endsWith("#review-stats")) throw Error("Statistics jump failed");
  }
  const result=await page.evaluate(async()=>{
   const images=[...document.querySelectorAll<HTMLImageElement>(".preview img")];
   await Promise.all(images.map(img=>img.decode()));
   return {images:images.length,reviews:document.querySelectorAll(".review").length,body_width:document.documentElement.scrollWidth,viewport:innerWidth};
  });
  if(result.images!==expected_screens||result.reviews!==expected_screens*expected_models||result.body_width>width||blocked.length) throw Error(JSON.stringify({result,blocked}));
  await page.locator("main > details[open] .preview").first().focus();
  await page.keyboard.press("Enter");
  await page.locator("dialog[open] img").evaluate((img:HTMLImageElement)=>img.decode());
  await page.keyboard.press("Escape");
  if(await page.locator("dialog[open]").count()) throw Error("Escape did not close screenshot");
  await page.locator("main > details[open] .preview").first().click();
  await page.locator("dialog[open] img").click();
  if(await page.locator("dialog[open]").count()) throw Error("Click did not close screenshot");
  await page.locator("main > details[open] .review summary").first().click();
  if(!await page.locator(".review[open]").count()) throw Error("Model review did not open");
  console.log(JSON.stringify({type:"result",...result,offline:true}));
  await page.close();
 }
} finally {await browser.close();}
