/* ============================================================================
   AITR Indore — Smart Order Management System Frontend (Vanilla ES6+ JS)
   Connects to C++ HTTP Server (http://localhost:8080) with graceful offline
   preview fallback when /api/orders is unreachable.
   ============================================================================ */

(() => {
  'use strict';

  const API_BASE = (() => {
    // If served directly from localhost:8080 (or same origin), use relative /api
    if (window.location.origin.startsWith('http://localhost:8080') ||
        window.location.origin.startsWith('http://127.0.0.1:8080')) {
      return window.location.origin;
    }
    return 'http://localhost:8080';
  })();

  const REQUEST_TIMEOUT_MS = 1600;

  // ==========================================================================
  // Application State
  // ==========================================================================
  const state = {
    connected: false,
    orders: [],
    inventory: [],
    logs: [],
    filter: 'All',
    search: '',
    activeSection: 'orders', // 'orders' | 'inventory'
    cardsView: false,
    selectedIds: new Set(),
    logTagFilter: 'ALL',
    nextOrderId: 1007,
    discountTargetId: null,
    lifecycle: {
      created: 0,
      destroyed: 0,
      polyCalls: 0,
      opPlusCalls: 0,
      templateCalls: 0,
      friendCalls: 0,
      exceptionCalls: 0
    },
    meta: {
      submittedBy: localStorage.getItem('aitr_submitted_by') || '[Your Name & Roll No.]',
      guidedBy: localStorage.getItem('aitr_guided_by') || '[Faculty Name]'
    }
  };

  // ==========================================================================
  // Seed Data (Offline Preview Mode)
  // ==========================================================================
  const SEED_INVENTORY = [
    { skuId: 501, name: 'Arduino Uno R4 Kit',      category: 'IoT Lab',     unitPrice: 1850,  stock: 24 },
    { skuId: 502, name: 'Raspberry Pi 5 (8GB)',    category: 'Embedded',    unitPrice: 6950,  stock: 12 },
    { skuId: 503, name: 'ESP32 DevKit v1 (Pair)',  category: 'IoT Lab',     unitPrice: 920,   stock: 38 },
    { skuId: 504, name: 'Mechanical Keyboard RGB', category: 'Peripherals', unitPrice: 3200,  stock: 15 },
    { skuId: 505, name: '27" QHD Coding Monitor',  category: 'Displays',    unitPrice: 18400, stock: 6  },
    { skuId: 506, name: 'C++ Primer (5th Ed.)',    category: 'Books',       unitPrice: 1250,  stock: 30 },
    { skuId: 507, name: 'USB-C Logic Analyzer',    category: 'Hardware',    unitPrice: 2450,  stock: 9  }
  ];

  const SEED_ORDERS = [
    {
      id: 1001, customerName: 'Aryan Sharma', email: 'aryan.csit@acropolis.in',
      type: 'StandardOrder', itemName: 'Arduino Uno R4 Kit', quantity: 2,
      baseAmount: 3700, discount: 370, promoCode: '10% OFF', shippingFee: 60,
      status: 'Pending', eta: '4-5 Days', createdAt: '2026-12-17'
    },
    {
      id: 1002, customerName: 'Riya Patidar', email: 'riya.csit@acropolis.in',
      type: 'ExpressOrder', itemName: 'Raspberry Pi 5 (8GB)', quantity: 1,
      baseAmount: 6950, discount: 500, promoCode: 'AITR500', shippingFee: 250,
      status: 'Pending', eta: 'Same-Day Air', createdAt: '2026-12-18'
    },
    {
      id: 1003, customerName: 'Kabir Mehta', email: 'kabir.csit@acropolis.in',
      type: 'StandardOrder', itemName: 'C++ Primer (5th Ed.)', quantity: 3,
      baseAmount: 3750, discount: 0, promoCode: '', shippingFee: 60,
      status: 'Delivered', eta: 'Delivered', createdAt: '2026-12-16'
    },
    {
      id: 1004, customerName: 'Ananya Joshi', email: 'ananya.csit@acropolis.in',
      type: 'ExpressOrder', itemName: '27" QHD Coding Monitor', quantity: 1,
      baseAmount: 18400, discount: 0, promoCode: '', shippingFee: 250,
      status: 'Pending', eta: 'Next-Day Courier', createdAt: '2026-12-19'
    },
    {
      id: 1005, customerName: 'Devansh Dubey', email: 'devansh.csit@acropolis.in',
      type: 'StandardOrder', itemName: 'ESP32 DevKit v1 (Pair)', quantity: 4,
      baseAmount: 3680, discount: 0, promoCode: '', shippingFee: 60,
      status: 'Delivered', eta: 'Delivered', createdAt: '2026-12-15'
    },
    {
      id: 1006, customerName: 'Sneha Chouhan', email: 'sneha.csit@acropolis.in',
      type: 'ExpressOrder', itemName: 'Mechanical Keyboard RGB', quantity: 1,
      baseAmount: 3200, discount: 0, promoCode: '', shippingFee: 250,
      status: 'Pending', eta: 'Same-Day Air', createdAt: '2026-12-19'
    }
  ];

  // ==========================================================================
  // Domain Math Helpers (mirrors C++ virtual Order::calculateTotal())
  // ==========================================================================
  function calcStandardTotal(netBase, shipping = 60) {
    return netBase + netBase * 0.05 + shipping; // 5% GST + surface shipping
  }

  function calcExpressTotal(netBase, fee = 250) {
    return netBase + netBase * 0.12 + fee; // 12% GST + express air fee
  }

  function calculateTotal(order) {
    if (typeof order.finalAmount === 'number' && !Number.isNaN(order.finalAmount)) {
      return order.finalAmount;
    }
    const netBase = Math.max(0, (order.baseAmount || 0) - (order.discount || 0));
    return order.type === 'ExpressOrder'
      ? calcExpressTotal(netBase, order.shippingFee ?? 250)
      : calcStandardTotal(netBase, order.shippingFee ?? 60);
  }

  function formatINR(value) {
    return '₹' + Number(value || 0).toLocaleString('en-IN', {
      minimumFractionDigits: 2,
      maximumFractionDigits: 2
    });
  }

  function timeNow() {
    const d = new Date();
    return d.toTimeString().slice(0, 8);
  }

  function escapeHtml(str) {
    return String(str ?? '')
      .replace(/&/g, '&amp;')
      .replace(/</g, '&lt;')
      .replace(/>/g, '&gt;')
      .replace(/"/g, '&quot;')
      .replace(/'/g, '&#39;');
  }

  // ==========================================================================
  // Fetch Helper with Timeout
  // ==========================================================================
  async function apiFetch(path, options = {}) {
    const controller = new AbortController();
    const timer = setTimeout(() => controller.abort(), REQUEST_TIMEOUT_MS);
    try {
      const res = await fetch(`${API_BASE}${path}`, {
        ...options,
        signal: controller.signal,
        headers: {
          'Content-Type': 'application/json',
          ...(options.headers || {})
        }
      });
      if (!res.ok) {
        const text = await res.text().catch(() => '');
        const err = new Error(text || `HTTP ${res.status}`);
        err.status = res.status;
        throw err;
      }
      const ct = res.headers.get('content-type') || '';
      return ct.includes('application/json') ? res.json() : res.text();
    } finally {
      clearTimeout(timer);
    }
  }

  // ==========================================================================
  // Logging (Live C++ OOP Execution Console)
  // ==========================================================================
  function tagClass(tag) {
    return 'tag-' + tag.replace(/[^A-Za-z]+/g, '-').replace(/^-|-$/g, '');
  }

  function pushLog(tag, message) {
    state.logs.push({
      id: Date.now() + Math.random(),
      time: timeNow(),
      tag,
      message
    });
    if (state.logs.length > 250) {
      state.logs.shift();
    }

    if (tag === 'VIRTUAL DISPATCH') state.lifecycle.polyCalls += 1;
    else if (tag === 'OPERATOR+') state.lifecycle.opPlusCalls += 1;
    else if (tag === 'TEMPLATE<T>') state.lifecycle.templateCalls += 1;
    else if (tag === 'FRIEND') state.lifecycle.friendCalls += 1;
    else if (tag === 'EXCEPTION') state.lifecycle.exceptionCalls += 1;

    renderConsole();
    updateKpis();
  }

  // ==========================================================================
  // Toast Notifications
  // ==========================================================================
  function showToast(title, message, kind = 'info', duration = 4200) {
    const container = document.getElementById('toastContainer');
    const el = document.createElement('div');
    el.className = `toast ${kind}`;
    el.innerHTML = `<div class="toast-title">${escapeHtml(title)}</div><div class="toast-msg">${escapeHtml(message)}</div>`;
    container.appendChild(el);
    setTimeout(() => {
      el.style.opacity = '0';
      el.style.transform = 'translateX(20px)';
      el.style.transition = 'all 0.22s ease';
      setTimeout(() => el.remove(), 240);
    }, duration);
  }

  // ==========================================================================
  // Normalize backend order schema flexibly
  // ==========================================================================
  function normalizeOrder(raw) {
    const typeRaw = String(raw.type || raw.orderType || 'StandardOrder');
    const isExpress = typeRaw.toLowerCase().includes('express');
    const statusRaw = String(raw.status || 'Pending');
    return {
      id: Number(raw.id ?? raw.orderId ?? 0),
      customerName: raw.customerName || raw.customer || 'Student User',
      email: raw.email || 'student.csit@acropolis.in',
      type: isExpress ? 'ExpressOrder' : 'StandardOrder',
      itemName: raw.itemName || raw.item || 'Hardware Kit',
      quantity: Number(raw.quantity ?? raw.qty ?? 1),
      baseAmount: Number(raw.baseAmount ?? raw.amount ?? 0),
      discount: Number(raw.discount ?? raw.discountApplied ?? 0),
      promoCode: raw.promoCode || raw.promoTag || '',
      shippingFee: Number(raw.shippingFee ?? (isExpress ? 250 : 60)),
      finalAmount: typeof raw.finalAmount === 'number' ? raw.finalAmount : undefined,
      status: statusRaw,
      eta: raw.eta || (statusRaw === 'Delivered' ? 'Delivered' : (isExpress ? 'Same-Day Air' : '4-5 Days')),
      createdAt: raw.createdAt || raw.date || new Date().toISOString().slice(0, 10)
    };
  }

  // ==========================================================================
  // Server Connection & Data Loading
  // ==========================================================================
  function updateConnectionPill(connected) {
    state.connected = connected;
    const pill = document.getElementById('statusPillBtn');
    const txt = document.getElementById('statusPillText');
    if (connected) {
      pill.classList.remove('offline');
      pill.classList.add('connected');
      txt.textContent = 'C++ Server Connected';
    } else {
      pill.classList.remove('connected');
      pill.classList.add('offline');
      txt.textContent = 'Offline Preview';
    }
  }

  async function loadBackendOrFallback({ silent = false } = {}) {
    try {
      const data = await apiFetch('/api/orders');
      const list = Array.isArray(data) ? data : (data.orders || []);
      state.orders = list.map(normalizeOrder);
      state.nextOrderId = state.orders.reduce((max, o) => Math.max(max, o.id), 1000) + 1;

      // Optional inventory endpoint
      try {
        const invData = await apiFetch('/api/inventory');
        state.inventory = Array.isArray(invData) ? invData : (invData.items || SEED_INVENTORY);
      } catch {
        state.inventory = SEED_INVENTORY.map((i) => ({ ...i }));
      }

      updateConnectionPill(true);
      state.lifecycle.created = state.orders.length;
      pushLog('FSTREAM', `HTTP 200 GET /api/orders -> synced ${state.orders.length} objects from C++ server`);
      pushLog('TEMPLATE<T>', `Repository<Order> loaded (${state.orders.length} live pointers)`);
      if (!silent) {
        showToast('C++ Server Connected', `Synced ${state.orders.length} live orders from localhost:8080`, 'success');
      }
    } catch {
      const wasConnected = state.connected;
      updateConnectionPill(false);

      if (state.orders.length === 0) {
        state.inventory = SEED_INVENTORY.map((i) => ({ ...i }));
        state.orders = SEED_ORDERS.map((o) => ({ ...o }));
        state.nextOrderId = 1007;
        state.lifecycle.created = state.orders.length;
        state.lifecycle.destroyed = 0;

        // Boot trace mirroring real C++ OOP startup
        pushLog('FSTREAM', 'localhost:8080/api/orders unreachable -> switched to Offline Preview mode');
        pushLog('TEMPLATE<T>', 'Instantiated Repository<Order> & Repository<InventoryItem>');
        state.orders.forEach((o) => {
          pushLog('CONSTRUCTOR', `${o.type}(#${o.id}, "${o.customerName}") allocated on heap`);
        });
        pushLog('VIRTUAL DISPATCH', `Order* vtable resolved calculateTotal() across ${state.orders.length} polymorphic orders`);
        pushLog('FSTREAM', 'Loaded cached CSV snapshot (6 orders, 7 inventory SKUs)');
      } else if (wasConnected) {
        pushLog('EXCEPTION', 'Lost connection to http://localhost:8080 — continuing in Offline Preview');
      } else if (!silent) {
        showToast('Offline Preview Active', 'Start your C++ HTTP server on localhost:8080 and click the status pill to reconnect.', 'warning');
      }
    }

    populateModalSelects();
    renderAll();
  }

  // ==========================================================================
  // Animated KPI Counters
  // ==========================================================================
  function animateNumber(el, target, formatter, duration = 420) {
    const startVal = Number(el.dataset.current || 0);
    el.dataset.current = String(target);
    if (Math.abs(target - startVal) < 0.01) {
      el.textContent = formatter(target);
      return;
    }
    const t0 = performance.now();
    function tick(now) {
      const p = Math.min(1, (now - t0) / duration);
      const ease = 1 - Math.pow(1 - p, 3);
      const cur = startVal + (target - startVal) * ease;
      el.textContent = formatter(cur);
      if (p < 1) requestAnimationFrame(tick);
      else el.textContent = formatter(target);
    }
    requestAnimationFrame(tick);
  }

  function updateKpis() {
    const total = state.orders.length;
    const stdCount = state.orders.filter((o) => o.type === 'StandardOrder').length;
    const expCount = total - stdCount;
    const revenue = state.orders.reduce((acc, o) => acc + calculateTotal(o), 0);
    const discounts = state.orders.reduce((acc, o) => acc + (o.discount || 0), 0);
    const liveObjects = state.orders.length + state.inventory.length;
    const oopTotal = state.lifecycle.polyCalls + state.lifecycle.opPlusCalls + state.lifecycle.templateCalls;

    animateNumber(document.getElementById('kpiTotalOrders'), total, (v) => String(Math.round(v)));
    document.getElementById('kpiStdCount').textContent = stdCount;
    document.getElementById('kpiExpCount').textContent = expCount;

    animateNumber(document.getElementById('kpiTotalRevenue'), revenue, (v) => formatINR(v));
    document.getElementById('kpiDiscountSaved').textContent = `Discounts applied: ${formatINR(discounts)}`;

    animateNumber(document.getElementById('kpiLiveObjects'), liveObjects, (v) => String(Math.round(v)));
    document.getElementById('kpiObjectLifecycle').textContent =
      `Created: ${state.lifecycle.created} | Destroyed: ${state.lifecycle.destroyed}`;

    animateNumber(document.getElementById('kpiOopExecuted'), oopTotal, (v) => String(Math.round(v)));
    document.getElementById('kpiOopBreakdown').textContent =
      `Poly: ${state.lifecycle.polyCalls} • op+: ${state.lifecycle.opPlusCalls} • Tmpl: ${state.lifecycle.templateCalls}`;

    document.getElementById('mergeCounter').textContent = `${state.selectedIds.size}/2`;
  }

  // ==========================================================================
  // Rendering: Orders Table / Card Grid / Inventory / Console
  // ==========================================================================
  function getFilteredOrders() {
    const q = state.search.trim().toLowerCase();
    return state.orders.filter((o) => {
      if (state.filter === 'StandardOrder' && o.type !== 'StandardOrder') return false;
      if (state.filter === 'ExpressOrder' && o.type !== 'ExpressOrder') return false;
      if (state.filter === 'Delivered' && o.status !== 'Delivered') return false;
      if (state.filter === 'Pending' && o.status === 'Delivered') return false;
      if (q) {
        const hay = `#${o.id} ${o.customerName} ${o.itemName} ${o.type} ${o.promoCode} ${o.status}`.toLowerCase();
        if (!hay.includes(q)) return false;
      }
      return true;
    });
  }

  function statusTagHtml(order) {
    if (order.status === 'Delivered') {
      return '<span class="status-tag delivered">✓ Delivered</span>';
    }
    if (order.type === 'ExpressOrder') {
      return `<span class="status-tag priority">⚡ ${escapeHtml(order.status)}</span>`;
    }
    return `<span class="status-tag pending">● ${escapeHtml(order.status)}</span>`;
  }

  function renderOrders() {
    const list = getFilteredOrders();
    const tbody = document.getElementById('ordersTableBody');
    const cardGrid = document.getElementById('ordersCardGrid');
    const emptyState = document.getElementById('emptyOrdersState');
    const tableWrap = document.getElementById('ordersTableWrap');

    document.getElementById('visibleOrderCount').textContent = `${list.length} shown`;

    if (list.length === 0) {
      tbody.innerHTML = '';
      cardGrid.innerHTML = '';
      emptyState.classList.remove('hidden');
      tableWrap.classList.add('hidden');
      cardGrid.classList.add('hidden');
      return;
    }

    emptyState.classList.add('hidden');
    if (state.cardsView) {
      tableWrap.classList.add('hidden');
      cardGrid.classList.remove('hidden');
    } else {
      tableWrap.classList.remove('hidden');
      cardGrid.classList.add('hidden');
    }

    tbody.innerHTML = list.map((o) => {
      const checked = state.selectedIds.has(o.id);
      const isExp = o.type === 'ExpressOrder';
      const finalAmt = calculateTotal(o);
      return `
        <tr class="${checked ? 'selected-row' : ''}">
          <td class="col-check">
            <input type="checkbox" data-action="select" data-id="${o.id}" ${checked ? 'checked' : ''} aria-label="Select order #${o.id}" />
          </td>
          <td><span class="order-id">#${o.id}</span></td>
          <td>
            <div class="customer-name">${escapeHtml(o.customerName)}</div>
            <div class="customer-sub">${escapeHtml(o.createdAt)}</div>
          </td>
          <td>
            <span class="class-badge ${isExp ? 'exp' : 'std'}">${isExp ? 'ExpressOrder' : 'StandardOrder'}</span>
          </td>
          <td>
            <div>${escapeHtml(o.itemName)} <span class="customer-sub">×${o.quantity}</span></div>
            ${o.discount > 0 ? `<span class="promo-pill">-${formatINR(o.discount)} ${o.promoCode ? `(${escapeHtml(o.promoCode)})` : ''}</span>` : ''}
          </td>
          <td class="text-right">
            <div class="amount-final">${formatINR(finalAmt)}</div>
            <div class="amount-base">Base ${formatINR(o.baseAmount)}</div>
          </td>
          <td>
            ${statusTagHtml(o)}
            <div class="eta-text">ETA: ${escapeHtml(o.eta)}</div>
          </td>
          <td class="text-right">
            <div class="row-actions">
              <button class="act-btn deliver" data-action="deliver" data-id="${o.id}" title="${o.status === 'Delivered' ? 'Already delivered' : 'Mark as Delivered / Promote'}">${o.status === 'Delivered' ? 'Done' : 'Deliver'}</button>
              <button class="act-btn discount" data-action="discount" data-id="${o.id}" title="Apply overloaded applyDiscount()">Discount</button>
              <button class="act-btn delete" data-action="delete" data-id="${o.id}" title="Delete object (invokes ~Order())">Delete</button>
            </div>
          </td>
        </tr>
      `;
    }).join('');

    cardGrid.innerHTML = list.map((o) => {
      const checked = state.selectedIds.has(o.id);
      const isExp = o.type === 'ExpressOrder';
      const finalAmt = calculateTotal(o);
      return `
        <article class="order-card ${checked ? 'selected-row' : ''}">
          <div class="oc-top">
            <div class="oc-meta">
              <input type="checkbox" data-action="select" data-id="${o.id}" ${checked ? 'checked' : ''} />
              <span class="order-id">#${o.id}</span>
            </div>
            <span class="class-badge ${isExp ? 'exp' : 'std'}">${isExp ? 'ExpressOrder' : 'StandardOrder'}</span>
          </div>
          <div>
            <div class="customer-name">${escapeHtml(o.customerName)}</div>
            <div class="customer-sub">${escapeHtml(o.itemName)} ×${o.quantity}</div>
            ${o.discount > 0 ? `<span class="promo-pill">-${formatINR(o.discount)} ${escapeHtml(o.promoCode)}</span>` : ''}
          </div>
          <div class="oc-bottom">
            <div>
              <div class="amount-final">${formatINR(finalAmt)}</div>
              <div class="eta-text">ETA: ${escapeHtml(o.eta)}</div>
            </div>
            ${statusTagHtml(o)}
          </div>
          <div class="row-actions" style="justify-content:flex-start;">
            <button class="act-btn deliver" data-action="deliver" data-id="${o.id}">${o.status === 'Delivered' ? 'Done' : 'Deliver'}</button>
            <button class="act-btn discount" data-action="discount" data-id="${o.id}">Discount</button>
            <button class="act-btn delete" data-action="delete" data-id="${o.id}">Delete</button>
          </div>
        </article>
      `;
    }).join('');
  }

  function renderInventory() {
    const grid = document.getElementById('inventoryGrid');
    document.getElementById('inventoryCountPill').textContent = `${state.inventory.length} SKUs`;
    grid.innerHTML = state.inventory.map((item) => {
      const low = item.stock <= 10;
      return `
        <article class="inv-card">
          <div class="inv-top">
            <span class="inv-cat">${escapeHtml(item.category)}</span>
            <span class="inv-stock ${low ? 'low' : 'ok'}">${item.stock} in stock</span>
          </div>
          <div class="inv-name">${escapeHtml(item.name)}</div>
          <div class="inv-price">${formatINR(item.unitPrice)}</div>
          <div class="customer-sub mono">SKU #${item.skuId}</div>
        </article>
      `;
    }).join('');
  }

  function renderConsole() {
    const body = document.getElementById('consoleBody');
    const filtered = state.logTagFilter === 'ALL'
      ? state.logs
      : state.logs.filter((l) => l.tag === state.logTagFilter);

    body.innerHTML = filtered.map((l) => `
      <div class="log-entry ${tagClass(l.tag)}">
        <span class="log-time">${escapeHtml(l.time)}</span>
        <span class="log-tag">[${escapeHtml(l.tag)}]</span>
        <span class="log-msg">${escapeHtml(l.message)}</span>
      </div>
    `).join('');

    document.getElementById('consoleStats').textContent = `${state.logs.length} events`;

    if (document.getElementById('autoScrollToggle').checked) {
      body.scrollTop = body.scrollHeight;
    }
  }

  function renderAll() {
    updateKpis();
    renderOrders();
    renderInventory();
    renderConsole();
  }

  // ==========================================================================
  // Modal Helpers
  // ==========================================================================
  function openModal(id) {
    document.getElementById(id).classList.remove('hidden');
  }

  function closeModal(id) {
    document.getElementById(id).classList.add('hidden');
  }

  function populateModalSelects() {
    const itemSel = document.getElementById('orderItemSelect');
    itemSel.innerHTML = state.inventory.map((i) =>
      `<option value="${i.skuId}">${escapeHtml(i.name)} — ${formatINR(i.unitPrice)} (${i.stock} left)</option>`
    ).join('');

    const selA = document.getElementById('mergeSelectA');
    const selB = document.getElementById('mergeSelectB');
    const orderOpts = state.orders.map((o) =>
      `<option value="${o.id}">#${o.id} [${o.type}] ${escapeHtml(o.customerName)} (${formatINR(calculateTotal(o))})</option>`
    ).join('');
    selA.innerHTML = orderOpts;
    selB.innerHTML = orderOpts;

    const selected = Array.from(state.selectedIds);
    if (selected.length >= 2) {
      selA.value = String(selected[0]);
      selB.value = String(selected[1]);
    } else if (state.orders.length >= 2) {
      selA.value = String(state.orders[0].id);
      selB.value = String(state.orders[1].id);
    }

    updatePolymorphicPreview();
    updateMergePreview();
  }

  function updatePolymorphicPreview() {
    const skuId = Number(document.getElementById('orderItemSelect').value);
    const qty = Math.max(1, Number(document.getElementById('orderQtyInput').value || 1));
    const item = state.inventory.find((i) => i.skuId === skuId) || state.inventory[0];
    const base = item ? item.unitPrice * qty : 0;
    const type = document.querySelector('input[name="orderType"]:checked')?.value || 'StandardOrder';

    const stdTotal = calcStandardTotal(base, 60);
    const expTotal = calcExpressTotal(base, 250);
    const diff = expTotal - stdTotal;

    document.getElementById('previewStdTotal').textContent = formatINR(stdTotal);
    document.getElementById('previewExpTotal').textContent = formatINR(expTotal);
    document.getElementById('previewDiffText').textContent =
      `Express surcharge delta (tax + priority fee): +${formatINR(diff)}`;
    document.getElementById('previewSignature').textContent = `${type}::calculateTotal()`;

    document.getElementById('compareStdCol').classList.toggle('highlighted', type === 'StandardOrder');
    document.getElementById('compareExpCol').classList.toggle('highlighted', type === 'ExpressOrder');
    document.querySelectorAll('.class-option').forEach((el) => {
      el.classList.toggle('active', el.dataset.type === type);
    });
  }

  function updateMergePreview() {
    const idA = Number(document.getElementById('mergeSelectA').value);
    const idB = Number(document.getElementById('mergeSelectB').value);
    const a = state.orders.find((o) => o.id === idA);
    const b = state.orders.find((o) => o.id === idB);
    const note = document.getElementById('mergeNoteText');

    if (!a || !b || a.id === b.id) {
      document.getElementById('mergeEqA').textContent = 'Select Order A';
      document.getElementById('mergeEqB').textContent = 'Select Order B';
      document.getElementById('mergeEqRes').textContent = 'Distinct Orders Required';
      note.textContent = 'Choose two different live orders to invoke operator+.';
      return;
    }

    const upgraded = (a.type === 'ExpressOrder' || b.type === 'ExpressOrder');
    const netBase = Math.max(0, a.baseAmount - a.discount) + Math.max(0, b.baseAmount - b.discount);
    const resultTotal = upgraded ? calcExpressTotal(netBase, 250) : calcStandardTotal(netBase, 60);

    document.getElementById('mergeEqA').textContent = `#${a.id} (${a.type === 'ExpressOrder' ? 'Exp' : 'Std'})`;
    document.getElementById('mergeEqB').textContent = `#${b.id} (${b.type === 'ExpressOrder' ? 'Exp' : 'Std'})`;
    document.getElementById('mergeEqRes').textContent =
      `${upgraded ? 'ExpressOrder' : 'StandardOrder'} • ${formatINR(resultTotal)}`;
    note.textContent = `Combined quantity: ${a.quantity + b.quantity} units • Net base: ${formatINR(netBase)}${upgraded ? ' • Auto-upgraded to ExpressOrder!' : ''}`;
  }

  // ==========================================================================
  // Domain Actions (API first -> graceful offline simulation)
  // ==========================================================================
  async function handleCreateOrder(e) {
    e.preventDefault();
    const type = document.querySelector('input[name="orderType"]:checked')?.value || 'StandardOrder';
    const customerName = document.getElementById('orderCustomerInput').value.trim();
    const qty = Number(document.getElementById('orderQtyInput').value || 1);
    const skuId = Number(document.getElementById('orderItemSelect').value);
    const promo = document.getElementById('orderPromoInput').value.trim();
    const forceInvalid = document.getElementById('orderForceInvalid').checked;
    const item = state.inventory.find((i) => i.skuId === skuId);

    try {
      if (forceInvalid || !customerName) {
        throw { name: 'InvalidOrderException', message: 'Rejected Order: base amount cannot be negative (-₹500.00) or customer empty.' };
      }
      if (!item || qty > item.stock) {
        throw { name: 'OutOfStockException', message: `Insufficient stock for "${item ? item.name : 'SKU'}": requested ${qty}, available ${item ? item.stock : 0}.` };
      }

      const baseAmount = item.unitPrice * qty;
      let discount = 0;
      if (promo.toUpperCase() === 'AITR10') discount = baseAmount * 0.10;
      else if (promo.toUpperCase() === 'WELCOME200') discount = Math.min(200, baseAmount * 0.25);

      const payload = {
        customerName,
        type,
        itemName: item.name,
        quantity: qty,
        baseAmount,
        discount,
        promoCode: discount > 0 ? promo.toUpperCase() : '',
        shippingFee: type === 'ExpressOrder' ? 250 : 60,
        status: 'Pending',
        eta: type === 'ExpressOrder' ? 'Same-Day Air' : '4-5 Days'
      };

      let created;
      if (state.connected) {
        const res = await apiFetch('/api/orders', { method: 'POST', body: JSON.stringify(payload) });
        created = normalizeOrder(res.order || res);
      } else {
        created = { id: state.nextOrderId++, ...payload, email: 'student.csit@acropolis.in', createdAt: new Date().toISOString().slice(0, 10) };
      }

      item.stock = Math.max(0, item.stock - qty);
      state.orders.unshift(created);
      state.lifecycle.created += 1;

      pushLog('CONSTRUCTOR', `${created.type}(#${created.id}, "${created.customerName}", qty=${created.quantity}) created`);
      pushLog('TEMPLATE<T>', `Repository<Order>::add(#${created.id}) [size=${state.orders.length}]`);
      pushLog('VIRTUAL DISPATCH', `${created.type}::calculateTotal() = ${formatINR(calculateTotal(created))}`);
      pushLog('FSTREAM', `Persisted Order #${created.id} -> data/orders.csv`);

      showToast(`${created.type} Created`, `Order #${created.id} • Final Bill ${formatINR(calculateTotal(created))}`, 'success');
      closeModal('createOrderModal');
      document.getElementById('orderForceInvalid').checked = false;
      document.getElementById('orderPromoInput').value = '';
      renderAll();
    } catch (err) {
      const code = err.name || 'OrderSystemException';
      pushLog('EXCEPTION', `CAUGHT [${code}] ${err.message}`);
      showToast(`Caught ${code}`, err.message, 'error', 5200);
    }
  }

  async function handleMergeOrders() {
    const idA = Number(document.getElementById('mergeSelectA').value);
    const idB = Number(document.getElementById('mergeSelectB').value);
    const removeOriginals = document.getElementById('mergeRemoveOriginals').checked;

    const a = state.orders.find((o) => o.id === idA);
    const b = state.orders.find((o) => o.id === idB);
    if (!a || !b || a.id === b.id) {
      showToast('Select Two Distinct Orders', 'Please pick two different orders for operator+.', 'warning');
      return;
    }

    const upgraded = (a.type === 'ExpressOrder' || b.type === 'ExpressOrder');
    const netBase = Math.max(0, a.baseAmount - a.discount) + Math.max(0, b.baseAmount - b.discount);

    try {
      let merged;
      if (state.connected) {
        const res = await apiFetch('/api/orders/merge', {
          method: 'POST',
          body: JSON.stringify({ orderIdA: a.id, orderIdB: b.id, removeOriginals })
        });
        merged = normalizeOrder(res.order || res);
      } else {
        merged = {
          id: state.nextOrderId++,
          customerName: a.customerName === b.customerName ? a.customerName : `${a.customerName} + ${b.customerName}`,
          email: a.email,
          type: upgraded ? 'ExpressOrder' : 'StandardOrder',
          itemName: `${a.itemName} + ${b.itemName}`,
          quantity: a.quantity + b.quantity,
          baseAmount: netBase,
          discount: 0,
          promoCode: 'MERGED(op+)',
          shippingFee: upgraded ? 250 : 60,
          status: 'Pending',
          eta: upgraded ? 'Merged Priority Air' : '4-5 Days',
          createdAt: new Date().toISOString().slice(0, 10)
        };
      }

      state.orders.unshift(merged);
      state.lifecycle.created += 1;
      pushLog('OPERATOR+', `Order #${a.id} + Order #${b.id} => ${merged.type} #${merged.id} (base=${formatINR(netBase)})`);
      pushLog('CONSTRUCTOR', `${merged.type}(#${merged.id}) constructed via operator+`);
      pushLog('VIRTUAL DISPATCH', `${merged.type}::calculateTotal() = ${formatINR(calculateTotal(merged))}`);

      if (removeOriginals) {
        state.orders = state.orders.filter((o) => o.id !== a.id && o.id !== b.id);
        state.lifecycle.destroyed += 2;
        pushLog('DESTRUCTOR', `~${a.type}(#${a.id}) & ~${b.type}(#${b.id}) freed after merge`);
      }

      state.selectedIds.clear();
      pushLog('FSTREAM', `Flushed merged state -> data/orders.csv (${state.orders.length} records)`);
      showToast('Orders Merged (operator+)', `Created ${merged.type} #${merged.id} (${formatINR(calculateTotal(merged))})`, 'success');
      closeModal('mergeOrdersModal');
      renderAll();
    } catch (err) {
      pushLog('EXCEPTION', `CAUGHT [MergeException] ${err.message}`);
      showToast('Merge Failed', err.message, 'error');
    }
  }

  async function handleDeliverOrder(id) {
    const order = state.orders.find((o) => o.id === id);
    if (!order || order.status === 'Delivered') return;
    order.status = 'Delivered';
    order.eta = 'Delivered';

    if (state.connected) {
      apiFetch(`/api/orders/${id}`, {
        method: 'PATCH',
        body: JSON.stringify({ status: 'Delivered' })
      }).catch(() => {});
    }
    pushLog('VIRTUAL DISPATCH', `Order* #${order.id}->promoteStatus("Delivered") via ${order.type}`);
    pushLog('FSTREAM', `Updated status for Order #${order.id} in data/orders.csv`);
    showToast('Order Delivered', `Order #${order.id} marked as Delivered.`, 'success');
    renderAll();
  }

  async function handleDeleteOrder(id) {
    const order = state.orders.find((o) => o.id === id);
    if (!order) return;

    if (state.connected) {
      try {
        await apiFetch(`/api/orders/${id}`, { method: 'DELETE' });
      } catch {
        // continue gracefully in offline state
      }
    }

    state.orders = state.orders.filter((o) => o.id !== id);
    state.selectedIds.delete(id);
    state.lifecycle.destroyed += 1;

    pushLog('TEMPLATE<T>', `Repository<Order>::removeById(#${id}) [size=${state.orders.length}]`);
    pushLog('DESTRUCTOR', `~${order.type}(#${id}) released heap resources`);
    pushLog('FSTREAM', `Updated data/orders.csv (${state.orders.length} records)`);
    showToast('Object Destroyed', `~${order.type}(#${id}) removed from memory.`, 'warning');
    renderAll();
  }

  function handleApplyDiscount(e) {
    e.preventDefault();
    const order = state.orders.find((o) => o.id === state.discountTargetId);
    if (!order) return;
    const mode = document.querySelector('input[name="discountOverload"]:checked')?.value || 'percent';

    try {
      if (mode === 'percent') {
        const pct = Number(document.getElementById('discountPercentInput').value || 0);
        if (pct <= 0 || pct > 80) throw new Error('Percentage must be between 1% and 80%.');
        order.discount = order.baseAmount * (pct / 100);
        order.promoCode = `${pct}% OFF`;
        pushLog('VIRTUAL DISPATCH', `applyDiscount(double=${pct}%) resolved on Order #${order.id}`);
      } else {
        const flat = Number(document.getElementById('discountFlatInput').value || 0);
        const code = document.getElementById('discountCodeInput').value.trim() || 'PROMO';
        if (flat <= 0 || flat >= order.baseAmount) throw new Error('Flat discount must be > ₹0 and less than base amount.');
        order.discount = flat;
        order.promoCode = code;
        pushLog('VIRTUAL DISPATCH', `applyDiscount(double=${flat}, string="${code}") resolved on Order #${order.id}`);
      }
      pushLog('FSTREAM', `Saved updated discount for Order #${order.id} -> data/orders.csv`);
      showToast('Discount Applied', `Order #${order.id} updated via function overloading (${order.promoCode}).`, 'success');
      closeModal('discountModal');
      renderAll();
    } catch (err) {
      pushLog('EXCEPTION', `CAUGHT [InvalidOrderException] ${err.message}`);
      showToast('Invalid Discount', err.message, 'error');
    }
  }

  function triggerException(excName) {
    const messages = {
      OutOfStockException: 'Requested 999 units of "Arduino Uno R4 Kit", only 24 available in Repository<InventoryItem>.',
      InvalidOrderException: 'Order constructor rejected negative base amount (-₹500.00).',
      DuplicateOrderIdException: `Order #${state.orders[0]?.id || 1001} already exists inside Repository<Order>!`,
      OrderNotFoundException: 'Repository<Order>::findById(404404) threw not-found exception.',
      FilePersistenceException: 'std::ofstream failed to open Z:/readonly/orders.csv for flushing.',
      UnauthorizedActionException: 'Customer role attempted Admin-only delete operation on protected Order*.'
    };
    const msg = messages[excName] || 'Simulated C++ runtime exception.';
    pushLog('EXCEPTION', `CAUGHT [${excName}] ${msg}`);
    showToast(`try/catch Caught: ${excName}`, msg, 'error', 5200);
  }

  function buildAuditReport() {
    const now = new Date().toLocaleString('en-IN');
    const header = [
      '========================================================================',
      '  ACROPOLIS INSTITUTE OF TECHNOLOGY & RESEARCH (AITR), INDORE',
      '  Dept. of CSIT — OOPM Mini Project | Friend Function Security Audit',
      `  Generated: ${now}  |  Mode: ${state.connected ? 'Live C++ Server' : 'Offline Preview'}`,
      '========================================================================',
      ''
    ].join('\n');

    let grandTotal = 0;
    const rows = state.orders.map((o) => {
      const total = calculateTotal(o);
      grandTotal += total;
      pushLog('FRIEND', `auditOrder(#${o.id}) accessed private base=${formatINR(o.baseAmount)}, disc=${formatINR(o.discount)}`);
      return [
        `[FRIEND AUDIT] Order #${o.id} (${o.type})`,
        `  Customer        : ${o.customerName} <${o.email}>`,
        `  Item & Qty      : ${o.itemName} x${o.quantity}`,
        `  private baseAmt : ${formatINR(o.baseAmount)}`,
        `  private discAmt : ${formatINR(o.discount)} ${o.promoCode ? `[${o.promoCode}]` : ''}`,
        `  Shipping / Fee  : ${formatINR(o.shippingFee)} (${o.type === 'ExpressOrder' ? '12% GST' : '5% GST'})`,
        `  Final Bill      : ${formatINR(total)}   |   Status: ${o.status}`,
        '------------------------------------------------------------------------'
      ].join('\n');
    }).join('\n');

    const footer = [
      '',
      `SUMMARY -> Live Orders: ${state.orders.length} | Inventory SKUs: ${state.inventory.length}`,
      `           Grand Polymorphic Revenue: ${formatINR(grandTotal)}`,
      '========================================================================'
    ].join('\n');

    return header + rows + footer;
  }

  function exportCsv() {
    const lines = ['OrderID,Type,Customer,Item,Qty,BaseAmount,Discount,PromoCode,ShippingFee,FinalAmount,Status,ETA'];
    state.orders.forEach((o) => {
      const esc = (v) => `"${String(v ?? '').replace(/"/g, '""')}"`;
      lines.push([
        o.id, o.type, esc(o.customerName), esc(o.itemName), o.quantity,
        o.baseAmount.toFixed(2), o.discount.toFixed(2), esc(o.promoCode),
        o.shippingFee.toFixed(2), calculateTotal(o).toFixed(2), o.status, esc(o.eta)
      ].join(','));
    });
    const blob = new Blob([lines.join('\n')], { type: 'text/csv;charset=utf-8;' });
    const url = URL.createObjectURL(blob);
    const a = document.createElement('a');
    a.href = url;
    a.download = 'aitr_orders_export.csv';
    a.click();
    URL.revokeObjectURL(url);
    pushLog('FSTREAM', `Exported ${state.orders.length} rows -> aitr_orders_export.csv`);
    showToast('CSV Exported', `Downloaded ${state.orders.length} order records.`, 'success');
  }

  // ==========================================================================
  // Event Wiring
  // ==========================================================================
  function bindEvents() {
    // Header buttons
    document.getElementById('statusPillBtn').addEventListener('click', () => loadBackendOrFallback());
    document.getElementById('syncCsvBtn').addEventListener('click', () => loadBackendOrFallback());
    document.getElementById('toggleConsoleBtn').addEventListener('click', () => {
      const layout = document.getElementById('workspaceLayout');
      if (window.innerWidth <= 980) {
        layout.classList.toggle('console-open-mobile');
      } else {
        layout.classList.toggle('console-collapsed');
      }
    });
    document.getElementById('btnCloseConsole').addEventListener('click', () => {
      const layout = document.getElementById('workspaceLayout');
      layout.classList.remove('console-open-mobile');
      if (window.innerWidth > 980) layout.classList.add('console-collapsed');
    });

    // Primary Action Toolbar Buttons
    document.getElementById('btnCreateOrder').addEventListener('click', () => {
      populateModalSelects();
      openModal('createOrderModal');
    });
    document.getElementById('btnMergeOrders').addEventListener('click', () => {
      populateModalSelects();
      openModal('mergeOrdersModal');
    });
    document.getElementById('btnTestException').addEventListener('click', () => openModal('exceptionModal'));
    document.getElementById('btnFriendAudit').addEventListener('click', () => {
      document.getElementById('auditReportContent').textContent = buildAuditReport();
      openModal('auditModal');
    });

    // Search & Filters
    document.getElementById('searchInput').addEventListener('input', (e) => {
      state.search = e.target.value;
      renderOrders();
    });

    document.querySelectorAll('.filter-pills .pill').forEach((pill) => {
      pill.addEventListener('click', () => {
        document.querySelectorAll('.filter-pills .pill').forEach((p) => p.classList.remove('active'));
        pill.classList.add('active');
        state.filter = pill.dataset.filter;
        renderOrders();
      });
    });

    // Section tabs & Card/Table toggle
    document.getElementById('viewOrdersTab').addEventListener('click', () => {
      state.activeSection = 'orders';
      document.getElementById('viewOrdersTab').classList.add('active');
      document.getElementById('viewInventoryTab').classList.remove('active');
      document.getElementById('ordersSection').classList.remove('hidden');
      document.getElementById('inventorySection').classList.add('hidden');
    });

    document.getElementById('viewInventoryTab').addEventListener('click', () => {
      state.activeSection = 'inventory';
      document.getElementById('viewInventoryTab').classList.add('active');
      document.getElementById('viewOrdersTab').classList.remove('active');
      document.getElementById('ordersSection').classList.add('hidden');
      document.getElementById('inventorySection').classList.remove('hidden');
    });

    document.getElementById('viewCardsToggle').addEventListener('click', (e) => {
      state.cardsView = !state.cardsView;
      e.currentTarget.classList.toggle('active', state.cardsView);
      e.currentTarget.textContent = state.cardsView ? '☰ Table' : '⊞ Cards';
      renderOrders();
    });

    // Delegated table & card grid actions
    const onOrderAction = (e) => {
      const target = e.target.closest('[data-action]');
      if (!target) return;
      const action = target.dataset.action;
      const id = Number(target.dataset.id);

      if (action === 'select') {
        if (target.checked) {
          if (state.selectedIds.size >= 2) {
            const first = state.selectedIds.values().next().value;
            state.selectedIds.delete(first);
          }
          state.selectedIds.add(id);
        } else {
          state.selectedIds.delete(id);
        }
        updateKpis();
        renderOrders();
      } else if (action === 'deliver') {
        handleDeliverOrder(id);
      } else if (action === 'discount') {
        state.discountTargetId = id;
        document.getElementById('discountTargetText').textContent = `Target Order #${id}`;
        openModal('discountModal');
      } else if (action === 'delete') {
        handleDeleteOrder(id);
      }
    };
    document.getElementById('ordersTableBody').addEventListener('click', onOrderAction);
    document.getElementById('ordersCardGrid').addEventListener('click', onOrderAction);

    // Console filters & clear
    document.getElementById('consoleFilters').addEventListener('click', (e) => {
      const chip = e.target.closest('.log-chip');
      if (!chip) return;
      document.querySelectorAll('.log-chip').forEach((c) => c.classList.remove('active'));
      chip.classList.add('active');
      state.logTagFilter = chip.dataset.tag;
      renderConsole();
    });

    document.getElementById('btnClearLogs').addEventListener('click', () => {
      state.logs = [];
      renderConsole();
    });

    // Close modals via X / Cancel / Backdrop click / Escape
    document.querySelectorAll('[data-close]').forEach((btn) => {
      btn.addEventListener('click', () => closeModal(btn.dataset.close));
    });
    document.querySelectorAll('.modal-backdrop').forEach((bd) => {
      bd.addEventListener('click', (e) => {
        if (e.target === bd) bd.classList.add('hidden');
      });
    });
    document.addEventListener('keydown', (e) => {
      if (e.key === 'Escape') {
        document.querySelectorAll('.modal-backdrop').forEach((bd) => bd.classList.add('hidden'));
      }
    });

    // Create Order modal live preview
    document.querySelectorAll('input[name="orderType"]').forEach((r) => {
      r.addEventListener('change', updatePolymorphicPreview);
    });
    document.getElementById('orderItemSelect').addEventListener('change', updatePolymorphicPreview);
    document.getElementById('orderQtyInput').addEventListener('input', updatePolymorphicPreview);
    document.getElementById('createOrderForm').addEventListener('submit', handleCreateOrder);

    // Merge modal
    document.getElementById('mergeSelectA').addEventListener('change', updateMergePreview);
    document.getElementById('mergeSelectB').addEventListener('change', updateMergePreview);
    document.getElementById('confirmMergeBtn').addEventListener('click', handleMergeOrders);

    // Exception Lab cards
    document.querySelectorAll('.exc-card').forEach((card) => {
      card.addEventListener('click', () => triggerException(card.dataset.exc));
    });

    // Friend Audit modal actions
    document.getElementById('btnCopyAudit').addEventListener('click', async () => {
      try {
        await navigator.clipboard.writeText(document.getElementById('auditReportContent').textContent);
        showToast('Copied!', 'Friend audit report copied to clipboard.', 'success');
      } catch {
        showToast('Copy Unavailable', 'Select and copy the report manually.', 'warning');
      }
    });
    document.getElementById('btnDownloadCsv').addEventListener('click', exportCsv);

    // Discount overload toggle & submit
    document.querySelectorAll('input[name="discountOverload"]').forEach((r) => {
      r.addEventListener('change', () => {
        const isPercent = r.value === 'percent' && r.checked;
        document.getElementById('discountPercentFields').classList.toggle('hidden', !isPercent);
        document.getElementById('discountFlatFields').classList.toggle('hidden', isPercent);
      });
    });
    document.getElementById('discountForm').addEventListener('submit', handleApplyDiscount);

    // Editable academic footer metadata
    const syncFooterMeta = () => {
      document.getElementById('submittedByText').textContent = state.meta.submittedBy;
      document.getElementById('guidedByText').textContent = state.meta.guidedBy;
    };
    syncFooterMeta();
    document.getElementById('editMetaBtn').addEventListener('click', () => {
      const sub = prompt('Submitted By (Name & Roll No.):', state.meta.submittedBy);
      if (sub !== null && sub.trim()) state.meta.submittedBy = sub.trim();
      const gui = prompt('Guided By (Faculty Name):', state.meta.guidedBy);
      if (gui !== null && gui.trim()) state.meta.guidedBy = gui.trim();
      localStorage.setItem('aitr_submitted_by', state.meta.submittedBy);
      localStorage.setItem('aitr_guided_by', state.meta.guidedBy);
      syncFooterMeta();
    });
  }

  // Boot
  document.addEventListener('DOMContentLoaded', () => {
    bindEvents();
    loadBackendOrFallback({ silent: true });
  });
})();
