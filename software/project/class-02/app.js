// Records are demonstration data held in memory, not bank transactions.
const donors = [
  {id:1,name:"武汉星河科技有限公司",kind:"企业",contact:"contact@example.com",identity:"营业执照",amount:100000,verified:true,banked:true,date:"2026-11-06",receipt:"DEMO-1106-01",certificate:"CERT-2026-0088"},
  {id:2,name:"李文华",kind:"个人",contact:"138****2188",identity:"身份证明",amount:28600,verified:true,banked:true,date:"2026-11-02",receipt:"DEMO-1102-02",certificate:""},
  {id:3,name:"楚天教育发展有限公司",kind:"企业",contact:"027-****9012",identity:"营业执照待核对",amount:18000,verified:false,banked:false,date:"2026-11-08",receipt:"",certificate:""}
];
const applications = [
  {id:1,name:"武汉市光谷实验小学",purpose:"教学设备采购",amount:18600,date:"2026-11-08",qualification:true,materials:true,educational:true,status:"待审核",note:""},
  {id:2,name:"黄石市第六中学",purpose:"校园图书补充",amount:32000,date:"2026-11-07",qualification:true,materials:true,educational:true,status:"已支出",note:"材料齐全",paidDate:"2026-11-07",receipt:"PAY-DEMO-1107"},
  {id:3,name:"宜昌市示范小学",purpose:"助学金发放",amount:14820,date:"2026-11-06",qualification:true,materials:true,educational:true,status:"已支出",note:"用途符合教育捐助范围",paidDate:"2026-11-06",receipt:"PAY-DEMO-1106"},
  {id:4,name:"黄冈市实验中学",purpose:"教学设施维护",amount:12500,date:"2026-11-08",qualification:true,materials:false,educational:true,status:"待补充",note:"缺少费用明细"}
];
// The monthly opening balance is derived from earlier dated demonstration entries.
let current = "overview", filter = "", query = "", dialogAction = null, returnFocus = null;
const content = document.getElementById("page-content");
const dialog = document.getElementById("dialog");
const form = document.getElementById("form");
const money = value => "¥ " + Number(value).toLocaleString("zh-CN", {minimumFractionDigits:2,maximumFractionDigits:2});
const escape = value => String(value ?? "").replace(/[&<>"']/g, char => ({"&":"&amp;","<":"&lt;",">":"&gt;",'"':"&quot;","'":"&#39;"}[char]));
const month = () => document.getElementById("month").value || "2026-11";
const names = {overview:"基金运营总览",donors:"捐助人管理",bank:"捐款入账",applications:"用款申请",certificates:"捐助证书",reports:"月度财务报表"};
const button = (label, action, id="") => `<button class="text-button" data-action="${action}" data-id="${id}">${label}</button>`;
const badge = text => `<span class="status ${["已支出","已认证","已入账","已授予","已通过"].includes(text)?"approved":text==="已拒绝"?"rejected":"review"}">${escape(text)}</span>`;
const donorStatus = d => d.verified?"已认证":"待核验";
const selectedIncome = () => donors.filter(d => d.banked && d.date.startsWith(month()));
const selectedExpense = () => applications.filter(a => a.status==="已支出" && a.paidDate.startsWith(month()));
const total = rows => rows.reduce((sum,row)=>sum+row.amount,0);
const opening = () => 1204670+total(donors.filter(d=>d.banked&&d.date.slice(0,7)<month()))-total(applications.filter(a=>a.status==="已支出"&&a.paidDate.slice(0,7)<month()));
const balance = () => 1204670 + total(donors.filter(d=>d.banked)) - total(applications.filter(a=>a.status==="已支出"));
function table(headers, rows) {
  return `<div class="table-scroll"><table class="table"><thead><tr>${headers.map(h=>`<th scope="col">${h}</th>`).join("")}</tr></thead><tbody>${rows.length?rows.join(""):`<tr><td colspan="${headers.length}" class="empty">没有符合条件的记录</td></tr>`}</tbody></table></div>`;
}
const cells = values => `<tr>${values.map(v=>`<td>${v}</td>`).join("")}</tr>`;
const section = (title,body,action="") => `<section class="work-section"><div class="panel-head"><h2>${title}</h2>${action}</div>${body}</section>`;
function stats() {
  const income=total(selectedIncome()), expense=total(selectedExpense()), start=opening();
  return `<div class="summary-grid">${[["本月收入",money(income)],["本月支出",money(expense)],["期初余额",money(start)],["期末余额",money(start+income-expense)]].map(([label,value])=>`<div class="stat-card"><div class="stat-label">${label}</div><div class="stat-value">${value}</div></div>`).join("")}</div>`;
}
function toolbar(statuses) {
  return `<div class="page-toolbar"><input id="query" aria-label="按名称查询" placeholder="按名称查询" value="${escape(query)}"><select id="filter" aria-label="状态筛选"><option value="">全部状态</option>${statuses.map(s=>`<option ${filter===s?"selected":""}>${s}</option>`).join("")}</select><button class="button" data-action="search">查询</button></div>`;
}
function render(page=current) {
  current=page;
  document.getElementById("page-name").textContent=names[page];
  document.getElementById("page-title").textContent=names[page];
  document.querySelectorAll(".nav-item").forEach(b=>{b.classList.toggle("active",b.dataset.page===page);b.setAttribute("aria-current",b.dataset.page===page?"page":"false");});
  let html="";
  if (page==="overview") {
    const pending=donors.filter(d=>!d.verified).length+applications.filter(a=>["待审核","待补充"].includes(a.status)).length;
    html=stats()+section("待处理事项",`<div class="overview-links"><div><strong>${pending} 项</strong><p>身份核验与用款审核</p></div><button class="button" data-page-link="donors">处理捐助请求</button><button class="button" data-page-link="applications">查看用款申请</button><button class="button" data-page-link="reports">查看收支明细</button></div>`)+section("近期用款申请",applicationTable(applications));
  }
  if (page==="donors") {
    const rows=donors.filter(d=>d.name.includes(query)&&(!filter||donorStatus(d)===filter));
    html=section("捐助请求与身份确认",toolbar(["待核验","已认证"])+table(["捐助人","类型","联系方式","本次捐助","身份状态","操作"],rows.map(d=>cells([escape(d.name),d.kind,escape(d.contact),money(d.amount),badge(donorStatus(d)),button(d.verified?"查看登记":"核验身份","verify",d.id)]))),`<button class="button primary" data-action="donate">登记捐助请求</button>`);
  }
  if (page==="bank") {
    html=section("银行存款登记",table(["捐助人","金额","身份状态","入账状态","回单编号","操作"],donors.map(d=>cells([escape(d.name),money(d.amount),badge(donorStatus(d)),badge(d.banked?"已入账":"待入账"),escape(d.receipt||"—"),d.banked?"已登记":d.verified?button("登记入账","bank",d.id):"先核验身份"]))));
  }
  if (page==="applications") {
    const rows=applications.filter(a=>a.name.includes(query)&&(!filter||a.status===filter));
    html=section("教育单位用款申请",toolbar(["待审核","待补充","已通过","已拒绝","已支出"])+applicationTable(rows),`<button class="button primary" data-action="apply">新建申请</button>`);
  }
  if (page==="certificates") {
    html=section("证书授予记录",table(["捐助人","捐助金额","证书编号","授予状态","操作"],donors.filter(d=>d.verified).map(d=>cells([escape(d.name),money(d.amount),escape(d.certificate||"—"),badge(d.certificate?"已授予":"待授予"),d.certificate?button("预览 / 打印","preview",d.id):button("授予证书","certificate",d.id)]))));
  }
  if (page==="reports") {
    html=stats()+section("收入明细",table(["入账日期","捐助人","回单编号","金额"],selectedIncome().map(d=>cells([d.date,escape(d.name),escape(d.receipt),money(d.amount)]))),`<button class="button primary" data-action="export">导出月报 CSV</button>`)+section("支出明细",table(["支出日期","教育单位","用途","付款凭证","金额"],selectedExpense().map(a=>cells([a.paidDate,escape(a.name),escape(a.purpose),escape(a.receipt),money(a.amount)]))))+`<p class="ledger-note">期初余额 + 本月收入 − 本月支出 = 期末余额。金额单位：人民币元。</p>`;
  }
  content.innerHTML=`<div class="content">${html}</div>`;
}
function applicationTable(rows) {
  return table(["申请单位","用途","金额","材料校验","审核状态","操作"],rows.map(a=>cells([escape(a.name),escape(a.purpose),money(a.amount),badge(a.qualification&&a.materials&&a.educational?"已通过":"待补充"),badge(a.status),a.status==="已通过"?button("登记支出","pay",a.id):button("查看 / 审核","review",a.id)])));
}
function field(label,name,type="text",value="",extra="") {
  return `<label>${label}<input name="${name}" type="${type}" value="${escape(value)}" ${extra}></label>`;
}
const check = (label,name,checked=false) => `<label class="check"><input name="${name}" type="checkbox" ${checked?"checked":""}>${label}</label>`;
function openDialog(title,fields,onSubmit,label="确认") {
  returnFocus=document.activeElement;
  document.getElementById("dialog-title").textContent=title;
  document.getElementById("dialog-fields").innerHTML=fields;
  document.getElementById("form-error").textContent="";
  document.getElementById("submit").textContent=label;
  document.getElementById("submit").hidden=!onSubmit;
  dialogAction=onSubmit;
  dialog.showModal();
}
function closeDialog() {dialog.close();returnFocus?.focus();}
function notify(text) {
  const notice=document.getElementById("notice");notice.textContent=text;notice.hidden=false;
  clearTimeout(notify.timer);notify.timer=setTimeout(()=>notice.hidden=true,4500);
}
function action(name,id) {
  const d=donors.find(row=>row.id===Number(id)), a=applications.find(row=>row.id===Number(id));
  if (name==="search") {query=document.getElementById("query").value.trim();filter=document.getElementById("filter").value;render();return;}
  if (name==="donate") openDialog("登记捐助请求",
    `<label>捐助类型<select name="kind"><option>个人</option><option>企业</option></select></label>`+
    field("姓名 / 企业名称","name","text","","required maxlength=80")+field("联系方式","contact","text","","required maxlength=80")+
    field("身份证明材料名称","identity","text","","required maxlength=80")+field("捐助金额（元）","amount","number","","required min=0.01 step=0.01"),
    data=>{donors.push({id:Math.max(...donors.map(d=>d.id))+1,name:data.get("name").trim(),kind:data.get("kind"),contact:data.get("contact").trim(),identity:data.get("identity").trim(),amount:Number(data.get("amount")),verified:false,banked:false,date:month()+"-08",receipt:"",certificate:""});},"提交请求");
  if (name==="verify" && d) openDialog("身份确认",`<p>${escape(d.name)} · ${d.kind}</p><p>材料：${escape(d.identity)}</p>`+(d.verified?"<p>已完成身份确认。</p>":check("已核对身份材料，与捐助人信息一致","confirmed")),d.verified?null:data=>{if(!data.has("confirmed"))throw Error("请先核对身份材料。");d.verified=true;},"接受并登记");
  if (name==="bank" && d && d.verified && !d.banked) openDialog("登记银行入账",`<p>${escape(d.name)} · ${money(d.amount)}</p>`+field("入账日期","date","date",month()+"-08","required")+field("银行回单编号","receipt","text","","required maxlength=80"),data=>{d.date=data.get("date");d.receipt=data.get("receipt").trim();d.banked=true;},"确认入账");
  if (name==="apply") openDialog("教育单位用款申请",field("申请学校 / 教育单位","name","text","","required maxlength=80")+field("资金用途","purpose","text","","required maxlength=100")+field("申请金额（元）","amount","number","","required min=0.01 step=0.01")+field("提交日期","date","date",month()+"-08","required")+check("已提供单位资质材料","qualification")+check("已提供预算与用途明细","materials"),data=>{applications.push({id:Math.max(...applications.map(a=>a.id))+1,name:data.get("name").trim(),purpose:data.get("purpose").trim(),amount:Number(data.get("amount")),date:data.get("date"),qualification:data.has("qualification"),materials:data.has("materials"),educational:false,status:"待审核",note:""});},"提交申请");
  if (name==="review" && a) {
    const locked=["已支出","已拒绝","已通过"].includes(a.status);
    openDialog("申请详情与合法性校验",`<p>${escape(a.name)} · ${money(a.amount)}</p><p>用途：${escape(a.purpose)}</p>`+
      (locked?`<p>状态：${a.status}</p><p>审核意见：${escape(a.note)}</p>`:
        check("教育单位资质有效","qualification",a.qualification)+check("预算与用途材料齐全","materials",a.materials)+check("用途符合教育捐助范围","educational",a.educational)+`<label>审核结果<select name="result"><option>已通过</option><option>待补充</option><option>已拒绝</option></select></label><label>审核意见<textarea name="note" required maxlength="200">${escape(a.note)}</textarea></label>`),
      locked?null:data=>{const valid=["qualification","materials","educational"].every(k=>data.has(k));if(data.get("result")==="已通过"&&!valid)throw Error("通过前须完成全部合法性校验。");for(const k of ["qualification","materials","educational"])a[k]=data.has(k);a.status=data.get("result");a.note=data.get("note").trim();},"保存审核");
  }
  if (name==="pay" && a && a.status==="已通过") openDialog("登记用款支出",`<p>${escape(a.name)} · ${money(a.amount)}</p><p>当前资金余额：${money(balance())}</p>`+field("支出日期","date","date",month()+"-08","required")+field("付款凭证编号","receipt","text","","required maxlength=80"),data=>{if(a.amount>balance())throw Error("资金余额不足，不能登记支出。");a.status="已支出";a.paidDate=data.get("date");a.receipt=data.get("receipt").trim();},"确认支出");
  if (name==="certificate" && d && d.verified && !d.certificate) openDialog("授予捐助证书",`<p>授予对象：${escape(d.name)}</p><p>捐助金额：${money(d.amount)}</p>`+field("证书编号","certificate","text",`CERT-2026-${String(d.id+88).padStart(4,"0")}`,"required maxlength=60"),data=>{const code=data.get("certificate").trim();if(donors.some(row=>row.certificate===code))throw Error("证书编号已存在。");d.certificate=code;},"确认授予");
  if (name==="preview" && d && d.certificate) {
    openDialog("捐助证书",`<article class="certificate"><h3>捐助证书</h3><p>编号：${escape(d.certificate)}</p><p>${escape(d.name)}：</p><p>感谢您向教育基金会捐助 ${money(d.amount)}，支持教育事业。</p><p>明德基金会</p></article><button type="button" class="button" id="print-certificate">打印证书</button>`,null);
    document.getElementById("print-certificate").onclick=()=>window.print();
  }
  if (name==="export") {
    const rows=[["月份","类别","对象","金额（元）","凭证"],...selectedIncome().map(d=>[month(),"收入",d.name,d.amount,d.receipt]),...selectedExpense().map(a=>[month(),"支出",a.name,a.amount,a.receipt]),[month(),"期初余额","",opening(),""],[month(),"收入合计","",total(selectedIncome()),""],[month(),"支出合计","",total(selectedExpense()),""],[month(),"期末余额","",opening()+total(selectedIncome())-total(selectedExpense()),""]];
    const csv=rows.map(row=>row.map(cell=>`"${String(cell).replace(/^[=+@-]/,"'$&").replace(/"/g,'""')}"`).join(",")).join("\r\n");
    const url=URL.createObjectURL(new Blob(["\ufeff"+csv],{type:"text/csv;charset=utf-8"})),link=document.createElement("a");link.href=url;link.download=`月度财务报表-${month()}.csv`;document.body.append(link);link.click();link.remove();setTimeout(()=>URL.revokeObjectURL(url),1000);notify("已生成月度报表。");
  }
}
document.addEventListener("click",event=>{
  const nav=event.target.closest("[data-page],[data-page-link]");
  if(nav){filter="";query="";render(nav.dataset.page||nav.dataset.pageLink);}
  const command=event.target.closest("[data-action]");
  if(command)action(command.dataset.action,command.dataset.id);
});
document.getElementById("month").addEventListener("change",()=>render());
document.getElementById("cancel").onclick=closeDialog;
dialog.addEventListener("cancel",()=>returnFocus?.focus());
form.addEventListener("submit",event=>{
  event.preventDefault();
  try {
    const data=new FormData(form);
    for(const [,value] of data)if(typeof value==="string"&&!value.trim())throw Error("请填写完整信息。");
    dialogAction?.(data);closeDialog();render();notify("记录已更新。");
  } catch(error) {document.getElementById("form-error").textContent=error.message;}
});
render();
