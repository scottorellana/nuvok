const { chromium } = require('playwright');
const { execFileSync } = require('child_process');

(async () => {
  const browser = await chromium.launch();
  const page = await browser.newPage({ viewport: { width: 1536, height: 1024 } });
  await page.goto(`file://${__dirname}/rcp.svg`);
  await page.screenshot({ path: `${__dirname}/out.png` });
  await browser.close();
  execFileSync('convert', [`${__dirname}/out.png`, '-strip', '-sampling-factor',
    '4:4:4', '-quality', '90', `${__dirname}/rcp_nino_bebe.jpg`]);
})();
