// Rasterises SVG files with Chromium. Usage: node rasterize.js jobs.json   [{svg, png, w, h}]
const fs = require('fs'); const { chromium } = require('playwright');
(async () => {
  const jobs = JSON.parse(fs.readFileSync(process.argv[2])); const b = await chromium.launch(); const p = await b.newPage();
  for (const j of jobs) {
    await p.setViewportSize({ width: j.w, height: j.h });
    await p.setContent(`<style>${j.css || ''} body{margin:0;background:transparent} svg{display:block}</style>` + fs.readFileSync(j.svg, 'utf8')); await p.evaluate(() => document.fonts.ready);
    await p.screenshot({ path: j.png, omitBackground: true });
  }
  await b.close();
})();
