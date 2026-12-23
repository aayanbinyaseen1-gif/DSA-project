/* ============================================================
   Second Serving — front end
   All the real work (heap, queue, hash table, graph, sorting)
   happens in the C++ server. This file only asks the server
   for data through /api/... and draws it.
   ============================================================ */

const CATEGORIES = [
  { name: "Cooked Meals", color: "#e0532f", icon: '<path d="M3 11h18a9 9 0 0 1-18 0z"/><path d="M8 7c0-1.2 1.2-1.6 1.2-3M12 7c0-1.2 1.2-1.6 1.2-3M16 7c0-1.2 1.2-1.6 1.2-3"/>' },
  { name: "Bakery",       color: "#c98a1e", icon: '<path d="M5 12a4 4 0 0 1 2-7.5h10A4 4 0 0 1 19 12v7H5z"/><path d="M9.5 8.5l1 2M13.5 8.5l1 2"/>' },
  { name: "Produce",      color: "#2e7a4b", icon: '<path d="M5 19C5 10 11 5 20 5c0 9-6 14-15 14z"/><path d="M5 19l8-8"/>' },
  { name: "Dairy",        color: "#3a7ca5", icon: '<path d="M9 3h6v3l2 3v12H7V9l2-3z"/><path d="M7 13h10"/>' },
  { name: "Packaged",     color: "#8b6b4a", icon: '<path d="M3 7.5l9-4 9 4v9l-9 4-9-4z"/><path d="M3 7.5l9 4 9-4M12 11.5v9"/>' },
];

const $ = (sel) => document.querySelector(sel);
const $$ = (sel) => Array.from(document.querySelectorAll(sel));
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));

function esc(text) {
  return String(text).replace(/[&<>"']/g, (c) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#39;" }[c]));
}
function category(name) {
  return CATEGORIES.find((c) => c.name === name) || { name, color: "#777", icon: '<circle cx="12" cy="12" r="7"/>' };
}
function catIcon(name) {
  return `<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round">${category(name).icon}</svg>`;
}
function plural(n, one, many) {
  return `${n} ${n === 1 ? one : many || one + "s"}`;
}
function freshness(daysLeft) {
  if (daysLeft <= 0) return { label: "today", cls: "f-red", color: "#e0532f" };
  if (daysLeft === 1) return { label: "tomorrow", cls: "f-orange", color: "#f4a259" };
  if (daysLeft <= 3) return { label: `${daysLeft} days`, cls: "f-yellow", color: "#efb03c" };
  return { label: `${daysLeft} days`, cls: "f-green", color: "#2e7a4b" };
}

// ------------------------------------------------------------
//  Talking to the C++ server
// ------------------------------------------------------------

async function getJSON(url) {
  const res = await fetch(url);
  return res.json();
}

async function postJSON(url, data = {}) {
  const res = await fetch(url, { method: "POST", body: new URLSearchParams(data) });
  return res.json();
}

let state = null;
const ui = {
  sort: "expiry",
  pantryMode: "shelf",
  bucketTable: "donors",
  tripId: null,       // delivery shown on the map
  routeFrom: null,
  routeTo: null,
  route: null,
};

async function refresh() {
  try {
    state = await getJSON("/api/state");
  } catch (err) {
    toast("Can't reach the C++ server. Is ./foodrescue running?", false);
    return;
  }
  renderHeader();
  renderOverview();
  renderPantryForms();
  renderHeap();
  renderSpoiled();
  renderRequests();
  renderRoutes();
  renderPartners();
  await loadShelf();
}

// Runs an action on the server, shows its message, then redraws
async function act(url, data) {
  const result = await postJSON(url, data);
  toast(result.message, result.ok);
  await refresh();
  return result;
}

// Sends a form. The server checks every value (Validation.cpp); if one is
// wrong it names the field, and the message is shown right under it.
async function submitForm(form, url) {
  clearErrors(form);
  const button = form.querySelector("[type=submit]");
  button.disabled = true;   // a double click must not send it twice
  try {
    const result = await act(url, Object.fromEntries(new FormData(form)));
    if (!result.ok && result.field) showError(form, result.field, result.message);
    return result;
  } catch (err) {
    toast("Can't reach the C++ server. Is ./foodrescue running?", false);
    return { ok: false };
  } finally {
    button.disabled = false;
  }
}

function showError(form, fieldName, message) {
  const input = form.querySelector(`[name="${fieldName}"]`);
  const box = input && input.closest(".field");
  if (!box) return;
  box.classList.add("bad");
  box.insertAdjacentHTML("beforeend", `<small class="field-error" role="alert">${esc(message)}</small>`);
  const target = input.type === "radio" ? form.querySelector(`[name="${fieldName}"]:checked`) || input : input;
  target.setAttribute("aria-invalid", "true");
  target.focus();
}

function clearErrors(scope) {
  scope.querySelectorAll(".field-error").forEach((el) => el.remove());
  scope.querySelectorAll(".field.bad").forEach((el) => el.classList.remove("bad"));
  scope.querySelectorAll("[aria-invalid]").forEach((el) => el.removeAttribute("aria-invalid"));
}

// Fixing a field removes its message
document.addEventListener("input", (e) => {
  const box = e.target.closest(".field.bad");
  if (box) clearErrors(box.parentElement);
});

function toast(message, ok = true) {
  const el = $("#toast");
  el.textContent = message;
  el.className = "toast show" + (ok ? "" : " bad");
  clearTimeout(toast.timer);
  toast.timer = setTimeout(() => (el.className = "toast" + (ok ? "" : " bad")), 3600);
}

function countUp(el, to) {
  const from = Number(el.dataset.value || 0);
  el.dataset.value = to;
  if (from === to) { el.textContent = to; return; }
  const start = performance.now();
  const step = (now) => {
    const p = Math.min(1, (now - start) / 700);
    const eased = 1 - Math.pow(1 - p, 3);
    el.textContent = Math.round(from + (to - from) * eased);
    if (p < 1) requestAnimationFrame(step);
  };
  requestAnimationFrame(step);
}

function locName(id) {
  const loc = state.locations[id];
  return loc ? loc.name : "?";
}

function fillSelect(select, options, placeholder) {
  const keep = select.value;
  select.innerHTML = (placeholder ? `<option value="" disabled>${placeholder}</option>` : "") +
    options.map((o) => `<option value="${o.value}">${esc(o.label)}</option>`).join("");
  if (options.some((o) => String(o.value) === keep)) select.value = keep;
}

// ------------------------------------------------------------
//  Navigation
// ------------------------------------------------------------

function showView() {
  let name = location.hash.slice(1) || "overview";
  if (!document.getElementById("view-" + name)) name = "overview";
  $$(".view").forEach((v) => v.classList.toggle("active", v.id === "view-" + name));
  $$("#tabs a").forEach((a) => a.classList.toggle("active", a.dataset.view === name));
  window.scrollTo({ top: 0 });
}
window.addEventListener("hashchange", showView);

// ------------------------------------------------------------
//  Header
// ------------------------------------------------------------

function renderHeader() {
  const dayEl = $("#dayNumber");
  if (dayEl.textContent !== String(state.today)) {
    dayEl.textContent = state.today;
    const cal = $("#calendar");
    cal.classList.remove("flip");
    void cal.offsetWidth;   // restart the animation
    cal.classList.add("flip");
  }
  const s = state.stats;
  $("#countPantry").textContent = s.itemsInStock || "";
  $("#countRequests").textContent = s.pendingRequests || "";
  $("#ticker").innerHTML = s.expiringToday
    ? `<b>${plural(s.expiringToday, "batch", "batches")}</b> must go out before tonight`
    : "Nothing in the pantry expires today";
}

// ------------------------------------------------------------
//  Overview
// ------------------------------------------------------------

function renderOverview() {
  const s = state.stats;

  let headline;
  if (s.itemsInStock === 0) headline = "The shelves are empty. <em>Time to call some donors.</em>";
  else if (s.expiringToday > 0) headline = `${plural(s.expiringToday, "batch needs", "batches need")} to go out <em>today</em>.`;
  else headline = "Nothing spoils today. <em>Let's keep it that way.</em>";
  $("#overviewHeadline").innerHTML = headline;

  countUp($("#statStock"), s.unitsInStock);
  countUp($("#statQueue"), s.pendingRequests);
  countUp($("#statDelivered"), s.unitsDelivered);
  countUp($("#statWasted"), s.unitsWasted);
  $("#statStockNote").textContent = `in ${plural(s.itemsInStock, "batch", "batches")}`;
  $("#statQueueNote").textContent = `${s.completedRequests} closed so far`;
  $("#statDeliveredNote").textContent = `over ${plural(s.deliveries, "trip")}`;
  $("#statWastedNote").textContent = s.unitsWasted ? "every one counts" : "none yet, nice";

  // Top of the heap
  $("#eatFirst").innerHTML = state.eatFirst.length
    ? state.eatFirst.map((item, i) => {
        const f = freshness(item.daysLeft);
        return `<li style="animation-delay:${i * 60}ms">
          <span class="rank" style="color:${category(item.category).color}">${catIcon(item.category)}</span>
          <div><b>${esc(item.name)}</b><small>${item.quantity} servings &middot; ${esc(item.category)} &middot; ${esc(item.donorName)}</small></div>
          <span class="pill ${f.cls}">${f.label}</span>
        </li>`;
      }).join("")
    : `<p class="empty">Nothing on the shelves.</p>`;

  // Activity log
  $("#diary").innerHTML = state.log.map((e) =>
    `<li class="k-${e.kind}"><span class="d-day">DAY ${e.day} &middot; ${e.kind.toUpperCase()}</span>${esc(e.text)}</li>`
  ).join("");

  // Leaderboard (sorted by the server with merge sort)
  const top = state.leaderboard.slice(0, 6);
  const max = Math.max(1, ...top.map((d) => d.unitsDonated));
  $("#leaderboard").innerHTML = top.map((d, i) => `
    <div class="lb-row">
      <span class="lb-pos">${i + 1}</span>
      <span class="lb-name">${esc(d.name)}<small>${esc(d.type)} &middot; ${esc(d.locationName)}</small></span>
      <div class="lb-bar"><i data-w="${(d.unitsDonated / max) * 100}"></i></div>
      <span class="lb-val">${d.unitsDonated}</span>
    </div>`).join("");
  requestAnimationFrame(() => $$("#leaderboard .lb-bar i").forEach((bar) => (bar.style.width = bar.dataset.w + "%")));

  $("#recentTrips").innerHTML = state.deliveries.length
    ? state.deliveries.slice(0, 4).map(tripCard).join("")
    : `<p class="empty">No trips yet. Serve a request to send food out.</p>`;
}

function tripCard(d) {
  const path = d.route.map((id) => `<span>${esc(locName(id))}</span>`).join("<i>&rarr;</i>");
  return `<div class="trip">
    <span class="trip-title"><span class="q">${d.quantity}&times;</span> ${esc(d.food)}</span>
    <span class="trip-km">${d.distance.toFixed(1)}<small> km</small></span>
    <span class="trip-sub">${esc(d.donorName)} &rarr; ${esc(d.orgName)} &middot; day ${d.day}</span>
    <div class="trip-path">${path}<button class="map-btn" data-trip="${d.id}">Show on map</button></div>
  </div>`;
}

document.addEventListener("click", (e) => {
  const btn = e.target.closest(".map-btn");
  if (!btn) return;
  location.hash = "#routes";
  showView();   // switch now, so the list can be scrolled
  selectTrip(Number(btn.dataset.trip));
});

// ------------------------------------------------------------
//  Pantry
// ------------------------------------------------------------

function buildChips(container, groupName, checkedName) {
  container.innerHTML = CATEGORIES.map((c) => `
    <label class="chip" style="--c:${c.color}">
      <input type="radio" name="${groupName}" value="${c.name}" ${c.name === checkedName ? "checked" : ""}>
      <span>${catIcon(c.name)}${c.name}</span>
    </label>`).join("");
}

function renderPantryForms() {
  fillSelect($("#donationDonor"), state.donors.map((d) => ({ value: d.id, label: `${d.name} (${d.locationName})` })));
  fillSelect($("#requestOrg"), state.organizations.map((o) => ({ value: o.id, label: `${o.name} (${o.locationName})` })));
  const places = state.locations.map((l) => ({ value: l.id, label: l.name }));
  $$(".location-select").forEach((s) => fillSelect(s, places));
  fillSelect($("#routeFrom"), places);
  fillSelect($("#routeTo"), places);
  if (ui.routeFrom !== null) $("#routeFrom").value = ui.routeFrom;
  if (ui.routeTo !== null) $("#routeTo").value = ui.routeTo;
  applyDonorRules();
  applyRequestLimit();
}

let shelfItems = [];
let shelfVersion = 0;
$("#searchFood").addEventListener("input", drawShelf);
async function loadShelf() {
  const version = ++shelfVersion;
  const data = await getJSON(`/api/inventory?sort=${ui.sort}`);
  if (version !== shelfVersion) return;
  shelfItems = data.items;
  renderMix();
  drawShelf();
}
function drawShelf() {
  const query = $("#searchFood").value.trim().toLowerCase();
  const data = {items: shelfItems.filter(item =>
    [item.name, item.category, item.donorName].some(value => value.toLowerCase().includes(query)))};
  const shelf = $("#shelf");
  if (!data.items.length && query) {
    shelf.innerHTML = '<p class="empty">No matches. Try another search.</p>';
    return;
  }
  if (!data.items.length) {
    shelf.innerHTML = `<p class="empty">The shelves are bare.</p>`;
    return;
  }
  shelf.innerHTML = data.items.map((item, i) => {
    const f = freshness(item.daysLeft);
    const c = category(item.category);
    const pct = Math.max(6, Math.min(100, (item.daysLeft / 7) * 100));
    return `<article class="tag" style="--c:${c.color}; animation-delay:${Math.min(i, 16) * 35}ms">
      <span class="tag-cat">${catIcon(item.category)}${esc(item.category)}</span>
      <h3>${esc(item.name)}</h3>
      <p class="tag-from">from ${esc(item.donorName)}</p>
      <div class="tag-foot">
        <span class="tag-qty"><b>${item.quantity}</b>servings</span>
        <span class="pill ${f.cls}">${f.label}</span>
      </div>
      <div class="fresh-bar"><i style="width:${pct}%; background:${f.color}"></i></div>
      <span class="tag-id">#${item.id} &middot; expires day ${item.expiryDay}</span>
    </article>`;
  }).join("");
}

$("#sortControl").addEventListener("click", (e) => {
  const btn = e.target.closest("button");
  if (!btn) return;
  ui.sort = btn.dataset.sort;
  $$("#sortControl button").forEach((b) => b.classList.toggle("on", b === btn));
  loadShelf();
});

$("#pantryMode").addEventListener("click", (e) => {
  const btn = e.target.closest("button");
  if (!btn) return;
  ui.pantryMode = btn.dataset.mode;
  $$("#pantryMode button").forEach((b) => b.classList.toggle("on", b === btn));
  $("#shelfBox").classList.toggle("hidden", ui.pantryMode !== "shelf");
  $("#heapBox").classList.toggle("hidden", ui.pantryMode !== "heap");
  if (ui.pantryMode === "heap") renderHeap();
});

// Draws the heap array as a binary tree. Node i has children 2i+1 and 2i+2.
function renderHeap() {
  const heap = state.heap;
  const svg = $("#heapTree");
  if (!heap.length) {
    svg.setAttribute("width", 0);
    $("#heapArray").innerHTML = `<p class="empty">The heap is empty.</p>`;
    return;
  }
  const levels = Math.floor(Math.log2(heap.length)) + 1;
  const width = Math.max(760, Math.pow(2, levels - 1) * 58);
  const levelGap = 84;
  const height = levels * levelGap + 26;
  const pos = (i) => {
    const depth = Math.floor(Math.log2(i + 1));
    const k = i - (Math.pow(2, depth) - 1);
    return { x: ((k + 0.5) * width) / Math.pow(2, depth), y: 34 + depth * levelGap };
  };
  const showNames = width / Math.pow(2, levels - 1) >= 70;

  let edges = "";
  let nodes = "";
  heap.forEach((item, i) => {
    const p = pos(i);
    if (i > 0) {
      const q = pos(Math.floor((i - 1) / 2));
      edges += `<line class="h-edge" x1="${q.x}" y1="${q.y}" x2="${p.x}" y2="${p.y}"/>`;
    }
    const f = freshness(item.daysLeft);
    const depth = Math.floor(Math.log2(i + 1));
    const label = item.name.length > 13 ? item.name.slice(0, 12) + "…" : item.name;
    nodes += `<g class="h-node ${f.cls}" data-i="${i}" style="animation-delay:${i * 25}ms">
      <title>[${i}] ${esc(item.name)}: ${item.quantity} servings, ${f.label}</title>
      <text class="h-idx" x="${p.x}" y="${p.y - 25}">[${i}]</text>
      <circle cx="${p.x}" cy="${p.y}" r="19"/>
      <text class="h-days" x="${p.x}" y="${p.y + 5}">${item.daysLeft}d</text>
      ${showNames || depth < 3 ? `<text class="h-name" x="${p.x}" y="${p.y + 34}">${esc(label)}</text>` : ""}
    </g>`;
  });
  svg.setAttribute("width", width);
  svg.setAttribute("height", height);
  svg.setAttribute("viewBox", `0 0 ${width} ${height}`);
  svg.innerHTML = edges + nodes;

  $("#heapArray").innerHTML = heap.map((item, i) =>
    `<div class="heap-cell" data-i="${i}"><small>[${i}] &middot; day ${item.expiryDay}</small><span>${esc(item.name)}</span></div>`
  ).join("");
}

function highlightHeap(i, on) {
  $$(`#heapTree .h-node[data-i="${i}"], #heapArray .heap-cell[data-i="${i}"]`).forEach((el) => el.classList.toggle("hl", on));
}
$("#heapArray").addEventListener("mouseover", (e) => { const c = e.target.closest(".heap-cell"); if (c) highlightHeap(c.dataset.i, true); });
$("#heapArray").addEventListener("mouseout", (e) => { const c = e.target.closest(".heap-cell"); if (c) highlightHeap(c.dataset.i, false); });
$("#heapTree").addEventListener("mouseover", (e) => { const n = e.target.closest(".h-node"); if (n) highlightHeap(n.dataset.i, true); });
$("#heapTree").addEventListener("mouseout", (e) => { const n = e.target.closest(".h-node"); if (n) highlightHeap(n.dataset.i, false); });

function renderSpoiled() {
  $("#spoiled").innerHTML = state.spoiled.length
    ? state.spoiled.map((item) =>
        `<span class="spoiled-item"><b>${esc(item.name)}</b> ${item.quantity} servings <small>from ${esc(item.donorName)} &middot; expired day ${item.expiryDay}</small></span>`
      ).join("")
    : `<p class="empty">Nothing has gone to waste. Close a day without serving the queue to see what happens.</p>`;
}

// The donation form only offers what the chosen donor can really give, and
// only as many days as that kind of food keeps. The rules come from the server.
function applyDonorRules() {
  const donor = state.donors.find((d) => d.id === Number($("#donationDonor").value));
  if (!donor) return;
  const allowed = state.donorRules[donor.type] || [];
  const chips = $$("#donationCategory input");
  chips.forEach((chip) => {
    chip.disabled = !allowed.includes(chip.value);
    chip.closest(".chip").title = chip.disabled ? `A ${donor.type.toLowerCase()} can't donate ${chip.value.toLowerCase()}` : "";
  });
  const checked = chips.find((c) => c.checked);
  if (!checked || checked.disabled) {
    const first = chips.find((c) => !c.disabled);
    if (first) first.checked = true;
  }
  $("#donorHint").textContent = `${donor.type}: can give ${allowed.join(", ").toLowerCase()}`;
  applyShelfLife();
}

function applyShelfLife() {
  const chip = $("#donationCategory input:checked");
  if (!chip) return;
  const max = state.shelfLife[chip.value];
  const slider = $("#shelfLife");
  slider.max = max;         // the browser lowers the value if it is now too high
  const v = Number(slider.value);
  $("#shelfLifeOut").textContent = v === 0 ? "today only" : plural(v, "day");
  $("#shelfLifeMax").textContent = `${max} days`;
}

$("#donationDonor").addEventListener("change", applyDonorRules);
$("#donationCategory").addEventListener("change", applyShelfLife);
$("#shelfLife").addEventListener("input", applyShelfLife);

// An organisation can ask for a few meals per person, not more
function applyRequestLimit() {
  const org = state.organizations.find((o) => o.id === Number($("#requestOrg").value));
  if (!org) return;
  const most = Math.min(5000, org.peopleServed * state.mealsPerPerson);
  const waiting = state.queue.concat(state.tickets).filter((r) => r.orgId === org.id)
    .reduce((sum, r) => sum + r.quantity - r.fulfilled, 0);
  $("#requestForm [name=quantity]").max = Math.max(1, most - waiting);
  $("#requestHint").textContent = `Feeds ${org.peopleServed} people: up to ${most} servings` +
    (waiting ? `, ${waiting} already waiting` : "");
}
$("#requestOrg").addEventListener("change", applyRequestLimit);

// Plus / minus buttons on number fields
document.addEventListener("click", (e) => {
  const btn = e.target.closest(".stepper button");
  if (!btn) return;
  const input = btn.parentElement.querySelector("input");
  const next = (Number(input.value) || 0) + Number(btn.dataset.step);
  input.value = Math.min(Number(input.max), Math.max(1, next));
  input.dispatchEvent(new Event("input", { bubbles: true }));
});

$("#donationForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const result = await submitForm(e.target, "/api/donations");
  if (result.ok) e.target.querySelector("[name=name]").value = "";
});

// ------------------------------------------------------------
//  Requests
// ------------------------------------------------------------

// One queue drawn front to rear. Requests with a ticket show its number.
function queueCards(q, emptyText) {
  if (!q.length) return `<p class="empty" style="width:100%">${emptyText}</p>`;
  return q.map((r, i) => {
    const c = category(r.category);
    const marker = i === 0 ? "FRONT" : i === q.length - 1 ? "REAR" : "";
    const cls = [i === 0 ? "front" : "", i === q.length - 1 && i !== 0 ? "rear" : ""].join(" ");
    const pct = (r.fulfilled / r.quantity) * 100;
    return `<div class="ticket ${cls}" style="--c:${c.color}; animation-delay:${i * 50}ms">
      ${marker ? `<span class="ticket-marker">${marker}</span>` : ""}
      <div class="ticket-top"><span>${r.ticket ? `Ticket T-${r.ticket}` : `R-${r.id}`}</span><span>${r.ticket ? `R-${r.id}` : `day ${r.day}`}</span></div>
      <h4>${esc(r.orgName)}</h4>
      <span class="ticket-cat">${catIcon(r.category)}${esc(r.category)}</span>
      <div class="ticket-bottom">
        <div class="ticket-progress"><span>${r.fulfilled} / ${r.quantity}</span><span class="status status-${r.status.toLowerCase()}">${r.status}</span></div>
        <div class="ticket-bar"><i style="width:${pct}%"></i></div>
      </div>
    </div>`;
  }).join("");
}

function renderRequests() {
  $("#queue").innerHTML = queueCards(state.queue, "Nobody is waiting for a ticket. New requests join at the rear.");
  $("#tickets").innerHTML = queueCards(state.tickets, "No tickets yet. Give a request a ticket and it can be delivered.");

  $("#ticketOne").disabled = !state.queue.length;
  $("#ticketAll").disabled = !state.queue.length;

  $("#deliveries").innerHTML = state.deliveries.length
    ? state.deliveries.map(tripCard).join("")
    : `<p class="empty">No trips yet.</p>`;

  $("#history").innerHTML = state.history.length
    ? `<thead><tr><th>Request</th><th>Organisation</th><th>Food</th><th>Servings</th><th>Asked on</th><th>Status</th></tr></thead>
       <tbody>${state.history.map((r) => `<tr>
          <td class="mono">R-${r.id}</td><td>${esc(r.orgName)}</td><td>${esc(r.category)}</td>
          <td class="mono">${r.fulfilled}/${r.quantity}</td><td class="mono">day ${r.day}</td>
          <td><span class="status status-${r.status.toLowerCase()}">${r.status}</span></td></tr>`).join("")}</tbody>`
    : `<tbody><tr><td class="empty">No requests closed yet.</td></tr></tbody>`;
}

$("#ticketOne").addEventListener("click", async () => {
  const first = $("#queue .ticket");
  if (first) {
    first.classList.add("leaving");
    await sleep(350);
  }
  await act("/api/ticket");
});

$("#ticketAll").addEventListener("click", async () => {
  const cards = $$("#queue .ticket");
  cards.forEach((t, i) => setTimeout(() => t.classList.add("leaving"), i * 90));
  await sleep(Math.min(900, cards.length * 90 + 250));
  await act("/api/ticket-all");
});

$("#requestForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const result = await submitForm(e.target, "/api/requests");
  if (!result.ok) return;
  const queue = $("#queue");
  queue.scrollTo({ left: queue.scrollWidth, behavior: "smooth" });
});

// ------------------------------------------------------------
//  Routes (graph + Dijkstra)
// ------------------------------------------------------------

// The page has two modes: normally it shows a delivery, but while the
// "Check any other route" box is open you can pick any two places.

function renderRoutes() {
  renderNextUp();

  const exists = state.deliveries.some((d) => d.id === ui.tripId);
  if (!$("#planner").open && !exists) {
    ui.tripId = null;
    if (state.deliveries.length) selectTrip(state.deliveries[0].id);   // newest first
    else clearRoute();
  }
  renderTripList();
  renderMap();
}

// The ticket at the front, with buttons to deliver. No ticket, no delivery.
function renderNextUp() {
  const next = state.tickets[0];
  const more = state.tickets.length > 1;
  $("#nextUp").innerHTML = next
    ? `<p><small>Next ticket: T-${next.ticket}</small><b>${esc(next.orgName)}</b>
         needs ${next.quantity - next.fulfilled} servings of ${esc(next.category)}</p>
       <button class="btn btn-primary btn-wide" id="sendNext" type="button">Match and send</button>
       ${more ? `<button class="btn btn-outline btn-wide" id="sendAll" type="button">Send all ${state.tickets.length} tickets</button>` : ""}`
    : state.queue.length
      ? `<p><small>No tickets ready</small>${plural(state.queue.length, "request")} waiting for a ticket. <a href="#requests">Give a ticket on the Requests page</a></p>`
      : `<p><small>No tickets ready</small>Nobody is waiting. <a href="#requests">Add a request</a></p>`;
}

function renderTripList() {
  $("#routeTrips").innerHTML = state.deliveries.length
    ? state.deliveries.map((d) => `
        <button type="button" class="trip trip-pick ${d.id === ui.tripId ? "on" : ""}" data-trip="${d.id}" aria-pressed="${d.id === ui.tripId}">
          <span class="trip-title"><span class="q">${d.quantity}&times;</span> ${esc(d.food)}</span>
          <span class="trip-km">${d.distance.toFixed(1)}<small> km</small></span>
          <span class="trip-sub">${esc(d.donorName)} &rarr; ${esc(d.orgName)} &middot; day ${d.day}</span>
        </button>`).join("")
    : `<p class="empty">No deliveries yet.</p>`;
}

function clearRoute() {
  ui.routeFrom = null;
  ui.routeTo = null;
  ui.route = null;
  $("#routeResult").innerHTML = "";
}

// Show one delivery on the map
async function selectTrip(id) {
  const trip = state.deliveries.find((d) => d.id === id);
  if (!trip) return;
  ui.tripId = id;
  $("#planner").open = false;
  ui.routeFrom = trip.route[0];
  ui.routeTo = trip.route[trip.route.length - 1];
  renderTripList();

  // Scroll the list (not the page) if the chosen delivery is out of sight
  const list = $("#routeTrips").getBoundingClientRect();
  const card = $("#routeTrips .on").getBoundingClientRect();
  if (card.top < list.top) $("#routeTrips").scrollTop -= list.top - card.top;
  else if (card.bottom > list.bottom) $("#routeTrips").scrollTop += card.bottom - list.bottom;

  await planRoute();
}

$("#routeTrips").addEventListener("click", (e) => {
  const btn = e.target.closest(".trip-pick");
  if (btn) selectTrip(Number(btn.dataset.trip));
});

$("#nextUp").addEventListener("click", async (e) => {
  const btn = e.target.closest("#sendNext, #sendAll");
  if (!btn) return;
  btn.disabled = true;
  const newestBefore = state.deliveries.length ? state.deliveries[0].id : 0;
  await act(btn.id === "sendAll" ? "/api/process-all" : "/api/process");
  const newest = state.deliveries[0];
  if (newest && newest.id !== newestBefore) selectTrip(newest.id);
});

$("#planner").addEventListener("toggle", () => {
  const open = $("#planner").open;
  $("#map").classList.toggle("picking", open);
  if (open) {
    ui.tripId = null;
    clearRoute();
    renderTripList();
    renderMap();
  } else if (ui.tripId === null) {
    clearRoute();
    renderRoutes();   // go back to the newest delivery
  }
});

function roadKm(a, b) {
  const r = state.roads.find((r) => (r.from === a && r.to === b) || (r.from === b && r.to === a));
  return r ? r.km : 0;
}

// A name next to a place, kept inside the edges of the map
function mapName(name, place, y, cls) {
  const anchor = place.x < 200 ? "start" : place.x > 500 ? "end" : "middle";
  const x = place.x + (anchor === "start" ? -22 : anchor === "end" ? 22 : 0);
  return `<text class="map-name ${cls}" x="${x}" y="${y}" text-anchor="${anchor}">${esc(name)}</text>`;
}

// ---- the real map behind the graph (data in map-data.js) ----

function baseMap() {
  const m = ISLAMABAD;
  const sectors = m.sectors.map(([name, x, y]) => `<text class="bg-sector" x="${x}" y="${y}">${name}</text>`).join("");
  return `<path class="hills" d="${m.hills}"/>
    <path class="park" d="${m.parks}"/>
    <path class="water" d="${m.water}"/>
    <path class="street street-3" d="${m.secondary}"/>
    <path class="street street-2" d="${m.primary}"/>
    <path class="street street-1" d="${m.trunk}"/>
    ${sectors}
    <text class="hills-label" x="150" y="52">Margalla Hills</text>
    <text class="park-label" x="212" y="262">F-9 Park</text>
    <text class="water-label" x="682" y="252" text-anchor="end">Rawal Lake</text>
    <text class="map-credit" x="694" y="634" text-anchor="end">Map data &copy; OpenStreetMap contributors</text>`;
}

// The street points from one sector to the next, in driving order
function streetPath(from, to) {
  const a = state.locations[from], b = state.locations[to];
  const forward = ISLAMABAD.links[`${a.name}|${b.name}`];
  if (forward) return forward;
  const backward = ISLAMABAD.links[`${b.name}|${a.name}`];
  return backward ? backward.slice().reverse() : [[a.x, a.y], [b.x, b.y]];
}

function pathD(points) {
  return points.map(([x, y], i) => `${i ? "L" : "M"}${x} ${y}`).join(" ");
}

function renderMap() {
  const L = state.locations;
  let out = "";

  out += baseMap();

  // Roads of the graph, drawn along the real streets
  state.roads.forEach((r) => {
    const d = pathD(streetPath(r.from, r.to));
    out += `<path class="road-outer" d="${d}"/><path class="road-inner" d="${d}"/>`;
  });

  // Route (drawn under the km labels so they stay readable)
  let van = "";
  if (ui.route && ui.route.path.length > 1) {
    const stops = ui.route.path;
    let points = [];
    for (let i = 1; i < stops.length; i++) points = points.concat(streetPath(stops[i - 1], stops[i]));
    const d = pathD(points);
    out += `<path class="route-line" id="routeLine" d="${d}"/>`;
    van = `<circle class="van" r="8"><animateMotion dur="${Math.max(2, ui.route.distance * 0.35)}s" repeatCount="indefinite" path="${d}"/></circle>`;
  }

  state.roads.forEach((r) => {
    const [mx, my] = ISLAMABAD.labels[`${L[r.from].name}|${L[r.to].name}`] || [(L[r.from].x + L[r.to].x) / 2, (L[r.from].y + L[r.to].y) / 2];
    out += `<g class="road-km"><rect x="${mx - 13}" y="${my - 8}" width="26" height="15" rx="7"/><text x="${mx}" y="${my + 3}">${r.km.toFixed(1)}</text></g>`;
  });
  out += van;

  // Count donors and organisations at each place
  const donorsAt = {}, orgsAt = {};
  state.donors.forEach((d) => (donorsAt[d.location] = (donorsAt[d.location] || 0) + 1));
  state.organizations.forEach((o) => (orgsAt[o.location] = (orgsAt[o.location] || 0) + 1));

  const exploredOrder = ui.route ? ui.route.explored : [];
  L.forEach((loc) => {
    const classes = ["m-node"];
    if (loc.id === ui.routeFrom) classes.push("is-from");
    if (loc.id === ui.routeTo) classes.push("is-to");
    const seenAt = exploredOrder.indexOf(loc.id);
    if (seenAt >= 0) classes.push("seen");
    let pins = "";
    if (donorsAt[loc.id]) {
      pins += `<rect class="pin-donor" x="${loc.x - 23}" y="${loc.y - 23}" width="13" height="13" rx="2" transform="rotate(45 ${loc.x - 16.5} ${loc.y - 16.5})"/>
               <text class="pin-count" x="${loc.x - 16.5}" y="${loc.y - 13.5}">${donorsAt[loc.id]}</text>`;
    }
    if (orgsAt[loc.id]) {
      pins += `<circle class="pin-org" cx="${loc.x + 16}" cy="${loc.y - 16}" r="8"/>
               <text class="pin-count" x="${loc.x + 16}" y="${loc.y - 13}">${orgsAt[loc.id]}</text>`;
    }
    out += `<g class="${classes.join(" ")}" data-id="${loc.id}">
      <circle class="seen-ring" cx="${loc.x}" cy="${loc.y}" r="14" style="animation-delay:${seenAt * 120}ms"/>
      <circle class="dot" cx="${loc.x}" cy="${loc.y}" r="9"/>
      ${pins}
      <text class="label" x="${loc.x}" y="${loc.y + 27}">${esc(loc.name)}</text>
    </g>`;
  });

  // Name the donor and the organisation of the selected delivery
  const trip = state.deliveries.find((d) => d.id === ui.tripId);
  if (trip) {
    const start = L[trip.route[0]], end = L[trip.route[trip.route.length - 1]];
    out += mapName(trip.donorName, start, start.y - 33, "name-donor") + mapName(trip.orgName, end, end.y + 44, "name-org");
  }

  $("#map").innerHTML = out;

  // Animate the route being drawn
  const line = $("#routeLine");
  if (line && ui.route.fresh) {
    const len = line.getTotalLength();
    line.style.strokeDasharray = len;
    line.style.strokeDashoffset = len;
    line.classList.add("draw");
    ui.route.fresh = false;
  }
}

async function planRoute() {
  const from = ui.routeFrom, to = ui.routeTo;
  if (from === null || to === null) return;
  $("#routeFrom").value = from;
  $("#routeTo").value = to;

  const res = await getJSON(`/api/route?from=${from}&to=${to}`);
  if (from !== ui.routeFrom || to !== ui.routeTo) return;   // another route was picked meanwhile
  if (!res.ok) { toast(res.message, false); return; }
  ui.route = { path: res.path, explored: res.explored, distance: res.distance, fresh: true };
  renderMap();

  const legs = [];
  for (let i = 1; i < res.path.length; i++) {
    const a = res.path[i - 1], b = res.path[i];
    legs.push(`<li><b>${esc(locName(a))} &rarr; ${esc(locName(b))}</b><span>${roadKm(a, b).toFixed(1)} km</span></li>`);
  }
  const trip = state.deliveries.find((d) => d.id === ui.tripId);
  const stops = res.path.length - 2;
  const places = `${esc(locName(from))} to ${esc(locName(to))}`;
  const how = from === to ? "same sector" : stops === 0 ? "direct" : `through ${plural(stops, "sector")}`;
  $("#routeResult").innerHTML = `
    <div class="route-top">
      <div>
        <h3>${trip ? `${trip.quantity} servings of ${esc(trip.food)}` : places}</h3>
        <p class="route-sub">${trip ? `${esc(trip.donorName)} to ${esc(trip.orgName)} &middot; request R-${trip.requestId} &middot; ` : ""}${how}</p>
      </div>
      <div class="route-km">${res.distance.toFixed(1)}<small>km</small></div>
    </div>
    ${legs.length ? `<ol class="legs">${legs.join("")}</ol>` : `<p class="note">No driving needed: both are in ${esc(locName(from))}.</p>`}
    <details class="how">
      <summary>How Dijkstra found this route</summary>
      <p class="note">It always settles the closest unvisited sector next, and stops once it reaches the destination.</p>
      <div class="explored">${res.explored.map((id, i) =>
        `<span class="${i === res.explored.length - 1 ? "last" : ""}">${i + 1}. ${esc(locName(id))}</span>`).join("")}</div>
    </details>`;
}

$("#map").addEventListener("click", (e) => {
  const node = e.target.closest(".m-node");
  if (!node || !$("#planner").open) return;
  const id = Number(node.dataset.id);
  if (ui.routeFrom === null || ui.routeTo !== null) {
    ui.routeFrom = id;          // start a new pick
    ui.routeTo = null;
    ui.route = null;
    $("#routeResult").innerHTML = "";
    $("#routeFrom").value = id;
    renderMap();
    toast(`Start: ${locName(id)}. Now click the destination.`);
  } else if (id === ui.routeFrom) {
    toast("That's the start. Pick a different destination.", false);
  } else {
    ui.routeTo = id;
    planRoute();
  }
});

$("#findRoute").addEventListener("click", () => {
  const from = Number($("#routeFrom").value), to = Number($("#routeTo").value);
  if (from === to) { toast("Pick two different sectors.", false); return; }
  ui.routeFrom = from;
  ui.routeTo = to;
  planRoute();
});

$("#swapRoute").addEventListener("click", () => {
  const a = $("#routeFrom").value;
  $("#routeFrom").value = $("#routeTo").value;
  $("#routeTo").value = a;
  if (ui.route) $("#findRoute").click();
});

// ------------------------------------------------------------
//  Partners (hash tables)
// ------------------------------------------------------------

function renderPartners() {
  $("#donorList").innerHTML = state.donors.map((d) => `
    <div class="partner">
      <span class="pid">D-${d.id}</span>
      <div><b>${esc(d.name)}</b><small>${esc(d.type)} &middot; ${esc(d.locationName)} &middot; bucket ${d.bucket}</small></div>
      <span class="partner-num">${d.unitsDonated}<small>donated</small></span>
    </div>`).join("");

  $("#orgList").innerHTML = state.organizations.map((o) => `
    <div class="partner">
      <span class="pid org">O-${o.id}</span>
      <div><b>${esc(o.name)}</b><small>${esc(o.type)} &middot; ${esc(o.locationName)} &middot; feeds ${o.peopleServed}</small></div>
      <span class="partner-num">${o.unitsReceived}<small>received</small></span>
    </div>`).join("");

  renderBuckets();
}

function renderBuckets() {
  const isDonors = ui.bucketTable === "donors";
  const buckets = isDonors ? state.donorBuckets : state.orgBuckets;
  const list = isDonors ? state.donors : state.organizations;
  const prefix = isDonors ? "D" : "O";
  const nameOf = {};
  list.forEach((x) => (nameOf[x.id] = x.name));

  $("#buckets").innerHTML = buckets.map((keys, b) => `
    <div class="bucket" data-b="${b}">
      <span class="b-idx">[${b}]</span>
      <span class="b-arrow"></span>
      <div class="chain">
        ${keys.map((k) => `<span class="b-node" data-key="${k}"><b>${prefix}-${k}</b><small>${esc(nameOf[k] || "")}</small></span><span class="b-arrow"></span>`).join("")}
        <span class="b-null">null</span>
      </div>
    </div>`).join("");
}

$("#bucketMode").addEventListener("click", (e) => {
  const btn = e.target.closest("button");
  if (!btn) return;
  ui.bucketTable = btn.dataset.table;
  $$("#bucketMode button").forEach((b) => b.classList.toggle("on", b === btn));
  $("#lookupResult").innerHTML = "";
  renderBuckets();
});

// Hash lookup: the server tells us the bucket and how many nodes it checked
$("#lookupForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const id = new FormData(e.target).get("id").trim();
  const res = await getJSON(`/api/lookup?table=${ui.bucketTable}&id=${encodeURIComponent(id)}`);
  if (!res.ok) { $("#lookupResult").textContent = res.message; return; }
  renderBuckets();

  const row = $(`.bucket[data-b="${res.bucket}"]`);
  row.classList.add("hl");
  const nodes = Array.from(row.querySelectorAll(".b-node"));
  const steps = res.found ? res.comparisons : nodes.length;
  for (let i = 0; i < steps; i++) {
    nodes[i].classList.add("checking");
    await sleep(380);
    if (res.found && i === steps - 1) nodes[i].classList.add("found");
    else nodes[i].classList.remove("checking");
  }

  $("#lookupResult").innerHTML = `h(${id}) = ${id} mod 7 = <b>${res.bucket}</b> &rarr; ` +
    (res.found
      ? `found <b>${esc(res.name)}</b> after ${plural(res.comparisons, "comparison")}`
      : `not found (checked ${plural(res.comparisons, "node")})`);
});

$("#donorForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const result = await submitForm(e.target, "/api/donors");
  if (result.ok) e.target.reset();
});

$("#orgForm").addEventListener("submit", async (e) => {
  e.preventDefault();
  const result = await submitForm(e.target, "/api/organizations");
  if (result.ok) e.target.reset();
});

// ------------------------------------------------------------
//  Day controls & start-up
// ------------------------------------------------------------

$("#nextDayBtn").addEventListener("click", () => { if (confirm("Advance one day? Any batches expiring today will be recorded as spoiled.")) act("/api/next-day"); });

$("#resetBtn").addEventListener("click", async () => {
  if (!confirm("Reset everything back to the sample data?")) return;
  ui.tripId = null;
  clearRoute();
  $("#searchFood").value = "";
  await act("/api/reset");
});

buildChips($("#donationCategory"), "category", "Cooked Meals");
buildChips($("#requestCategory"), "category", "Cooked Meals");
showView();
refresh();

// Always chart the entire pantry, even when the shelf is filtered.
function renderMix() {
  const total = shelfItems.reduce((sum, item) => sum + item.quantity, 0);
  let start = 0;
  const stops = [];
  const rows = CATEGORIES.map(c => {
    const amount = shelfItems.filter(i => i.category === c.name)
      .reduce((sum, item) => sum + item.quantity, 0);
    const end = start + (total ? 100 * amount / total : 0);
    stops.push(`${c.color} ${start}% ${end}%`);
    start = end;
    return `<div><i style="background:${c.color}"></i>${c.name}<b>${amount}</b></div>`;
  });
  const paint = total ? 'conic-gradient(' + stops.join(',') + ')' : 'var(--line)';
  $("#mix").innerHTML = `<h2>Pantry by category</h2><div class="mixChart">
    <div class="ring" style="background:${paint}"><span><b>${total}</b>servings</span></div>
    <div class="key">${rows.join('')}</div></div>`;
}
