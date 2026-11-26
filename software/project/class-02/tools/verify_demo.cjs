// Run with Playwright available through Node's module search path.
const { chromium } = require("playwright");
const assert = require("node:assert/strict");
const path = require("node:path");
const fs = require("node:fs/promises");
const { pathToFileURL } = require("node:url");

async function main() {
  const root = path.resolve(__dirname, "..");
  const evidence = path.join(root, "report/assets/html-verification");
  await fs.mkdir(evidence, { recursive: true });
  const browser = await chromium.launch({
    headless: true, channel: process.env.BROWSER_CHANNEL || "msedge",
  });
  try {
    const page = await browser.newPage({ viewport: { width: 1440, height: 1000 } });
    const errors = [];
    page.on("pageerror", error => errors.push(error.message));
    await page.goto(pathToFileURL(path.join(root, "index.html")).href);
    const nav = name => page.locator(`[data-page="${name}"]`).click();
    const row = name => page.locator("tbody tr").filter({ hasText: name });
    const submit = () => page.locator("#submit").click();
    const fill = (name, value) => page.locator(`[name="${name}"]`).fill(value);
    const screenshot = async name => {
      await page.screenshot({
        path: path.join(evidence, name + ".png"), fullPage: true,
      });
      const target = await page.locator("#dialog").isVisible()
        ? page.locator("#dialog")
        : page.locator(currentPageSelector(name));
      await target.screenshot({ path: path.join(evidence, name + "-detail.png") });
    };
    const totals = async expected => {
      const values = await page.locator(".stat-value").allTextContents();
      assert.deepEqual(values.map(s => Number(s.replace(/[^\d.]/g, ""))), expected);
    };

    await nav("reports");
    await totals([128600, 46820, 1204670, 1286450]);
    await nav("donors");
    await page.getByRole("button", { name: "登记捐助请求", exact: true }).click();
    await fill("name", "流程验证个人（演示）");
    await fill("contact", "demo@example.com");
    await fill("identity", "个人身份证明（模拟材料）");
    await fill("amount", "18000");
    await submit();
    assert.match(await row("流程验证个人（演示）").innerText(), /待核验/);
    await nav("bank");
    assert.match(await row("流程验证个人（演示）").innerText(), /先核验身份/);
    assert.equal(await row("流程验证个人（演示）").getByRole("button").count(), 0);
    await nav("reports");
    await totals([128600, 46820, 1204670, 1286450]);
    await nav("donors");
    await row("流程验证个人（演示）").getByRole("button").click();
    await submit();
    assert.match(await page.locator("#form-error").innerText(), /请先核对身份材料/);
    await page.locator('[name="confirmed"]').check();
    await submit();
    assert.match(await row("流程验证个人（演示）").innerText(), /已认证/);
    await nav("bank");
    await row("流程验证个人（演示）").getByRole("button").click();
    await fill("date", "2026-11-16");
    await fill("receipt", "DEMO-VERIFY-IN-001");
    await submit();
    assert.match(await row("流程验证个人（演示）").innerText(), /已入账/);
    await screenshot("01-donation-banked");
    await nav("certificates");
    await row("流程验证个人（演示）").getByRole("button").click();
    await fill("certificate", "CERT-DEMO-VERIFY-001");
    await submit();
    assert.match(await row("流程验证个人（演示）").innerText(), /已授予/);
    await row("流程验证个人（演示）").getByRole("button").click();
    assert.match(await page.locator(".certificate").innerText(), /18,000.00/);
    await screenshot("02-donation-certificate");
    await page.locator("#cancel").click();
    await nav("reports");
    await totals([146600, 46820, 1204670, 1304450]);
    await screenshot("03-donation-report");

    await nav("applications");
    await page.getByRole("button", { name: "新建申请", exact: true }).click();
    await fill("name", "流程验证小学（演示）");
    await fill("purpose", "教学图书采购（模拟申请）");
    await fill("amount", "18600");
    await fill("date", "2026-11-16");
    await page.locator('[name="qualification"]').check();
    await submit();
    assert.match(await row("流程验证小学（演示）").innerText(), /待审核/);
    await row("流程验证小学（演示）").getByRole("button").click();
    await fill("note", "核对模拟资质、预算和教育用途");
    await submit();
    assert.match(await page.locator("#form-error").innerText(), /全部合法性校验/);
    await page.locator('[name="materials"]').check();
    await page.locator('[name="educational"]').check();
    await submit();
    assert.match(await row("流程验证小学（演示）").innerText(), /已通过/);
    await screenshot("04-application-approved");
    await nav("reports");
    await totals([146600, 46820, 1204670, 1304450]);
    await nav("applications");
    await row("流程验证小学（演示）").getByRole("button").click();
    await fill("date", "2026-11-16");
    await fill("receipt", "DEMO-VERIFY-OUT-001");
    await submit();
    assert.match(await row("流程验证小学（演示）").innerText(), /已支出/);
    await screenshot("05-application-paid");
    await nav("reports");
    await totals([146600, 65420, 1204670, 1285850]);
    assert.match(await row("流程验证个人（演示）").innerText(), /DEMO-VERIFY-IN-001/);
    assert.match(await row("流程验证小学（演示）").innerText(), /DEMO-VERIFY-OUT-001/);
    await screenshot("06-final-report");
    const downloadPromise = page.waitForEvent("download");
    await page.getByRole("button", { name: "导出月报 CSV" }).click();
    const download = await downloadPromise;
    const csv = path.join(evidence, "月度财务报表-流程验证.csv");
    await download.saveAs(csv);
    const data = await fs.readFile(csv, "utf8");
    for (const value of ["146600", "65420", "1285850", "DEMO-VERIFY-IN-001", "DEMO-VERIFY-OUT-001"]) {
      assert.ok(data.includes(`"${value}"`), value);
    }
    await page.reload();
    await nav("reports");
    await totals([128600, 46820, 1204670, 1286450]);
    assert.deepEqual(errors, []);
    console.log("PASS: donation, identity guard, bank entry, certificate, application, review guard, payment, monthly totals, CSV, refresh reset; 6 screenshots saved.");
  } finally {
    await browser.close();
  }
}

function currentPageSelector(name) {
  if (name === "03-donation-report") return ".summary-grid";
  return name.includes("report") ? ".content" : ".work-section";
}

main().catch(error => { console.error(error); process.exitCode = 1; });
