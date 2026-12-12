(() => {
  let state = null;
  let selectedBagId = null;
  let selectedBagType = "Standard";
  let autoTimer = null;
  let lastNotifCount = 0;

  const bagNodes = new Map();

  const STAGE_X = {
    0: 21.8,
    1: 36.2,
    2: 50.2,
    3: 64.2,
    4: 77.5,
    5: 92.2,
  };

  const STAGE_BOTTOM = {
    0: 76,
    1: 76,
    2: 76,
    3: 76,
    4: 94,
    5: 62,
  };

  const STRATEGY_HINTS = {
    fastest: "Direct conveyor path; priority bags bypass general sorting.",
    transfer: "Routes connecting bags through the Transfer Hub before loading.",
  };

  const $ = (id) => document.getElementById(id);

  function updateTagsSummary() {
    const active = [];
    if ($("chkPriority").checked) active.push("Priority");
    if ($("chkFragile").checked) active.push("Fragile Care");
    if ($("chkHold").checked) active.push("Security Hold");

    $("tagsSummary").textContent = active.length ? active.join(", ") : "No special tags";
  }

  function updateBagPreview() {
    const passenger = $("inpPassenger").value.trim() || "Guest";
    const flight = $("inpFlight").value.trim() || "MS-100";
    const weight = parseFloat($("inpWeight").value) || 18.5;
    const selectedType = selectedBagType;

    $("actorNameplate").textContent = `${passenger.split(" ")[0]} / ${flight}`;
    $("previewWeightLabel").textContent = `${weight.toFixed(1)}kg`;
    $("scaleDisplay").textContent = `${weight.toFixed(1)} kg`;

    const bagEl = $("draggableBag");
    bagEl.classList.remove("standard", "oversize", "fragile");
    bagEl.classList.add(selectedType.toLowerCase());

    $("previewTypeLabel").textContent =
      selectedType === "Oversize" ? "OVS" : selectedType === "Fragile" ? "FRG" : "STD";

    const dots = $("previewTagDots");
    dots.innerHTML = "";
    if ($("chkPriority").checked) dots.innerHTML += "<span>P</span>";
    if ($("chkFragile").checked) dots.innerHTML += "<span>F</span>";
    if ($("chkHold").checked) dots.innerHTML += "<span>H</span>";

    updateTagsSummary();
  }

  async function api(url, method = "GET", body = null) {
    const opts = { method, headers: {} };
    if (body !== null) {
      opts.headers["Content-Type"] = "application/json";
      opts.body = JSON.stringify(body);
    }
    const res = await fetch(url, opts);
    if (!res.ok) throw new Error(`HTTP ${res.status}`);
    const ct = res.headers.get("content-type") || "";
    return ct.includes("application/json") ? res.json() : res.text();
  }

  function showToast(text) {
    const stack = $("toastStack");
    const div = document.createElement("div");
    div.className = "toast";
    div.textContent = text;
    stack.appendChild(div);
    setTimeout(() => {
      div.style.opacity = "0";
      div.style.transition = "opacity 0.25s";
      setTimeout(() => div.remove(), 260);
    }, 3000);
  }

  function render(newState) {
    state = newState;

    $("kpiTotal").textContent = state.stats.total;
    $("kpiTransit").textContent = state.stats.inTransit;
    $("kpiHeld").textContent = state.stats.held;
    $("kpiDelivered").textContent = state.stats.delivered;

    const isTransfer = state.strategy.toLowerCase().includes("transfer");
    const stratVal = isTransfer ? "transfer" : "fastest";
    setSingleDropdownValue("strategyMenu", "strategySummary", stratVal);
    $("strategyHint").textContent = STRATEGY_HINTS[stratVal];

    const selectedBag = state.bags.find((b) => b.id === selectedBagId) || null;
    for (let i = 0; i < 6; i++) {
      const sign = $(`sign-${i}`);
      if (!sign) continue;
      sign.classList.remove("on-route", "current-route");
      if (selectedBag) {
        if (selectedBag.route.includes(i)) sign.classList.add("on-route");
        if (selectedBag.currentCheckpointId === i) sign.classList.add("current-route");
      }
    }

    const expressPath = $("expressTrackPath");
    const usesExpress = selectedBag && !selectedBag.route.includes(2);
    expressPath.classList.toggle("active-express", Boolean(usesExpress));

    const anyHeld = state.bags.some((b) => b.isHeld);
    $("station-1").classList.toggle("has-hold", anyHeld);

    const anyAtHandler = state.bags.some((b) => b.currentCheckpointId === 4 && !b.isDelivered);
    $("handlerActor").classList.toggle("loading-bag", anyAtHandler);

    const anyAtSorter = state.bags.some((b) => b.currentCheckpointId === 2);
    $("diverterArm").style.transform = anyAtSorter ? "rotate(-18deg)" : "rotate(0deg)";

    renderBagsOnBelt();
    renderTable();
    renderNotifications();
  }

  function renderBagsOnBelt() {
    const layer = $("bagsLayer");
    const activeIds = new Set(state.bags.map((b) => b.id));

    for (const [id, el] of bagNodes.entries()) {
      if (!activeIds.has(id)) {
        el.remove();
        bagNodes.delete(id);
      }
    }

    const stageCounts = {};
    state.bags.forEach((bag) => {
      const st = bag.currentCheckpointId;
      stageCounts[st] = stageCounts[st] || 0;
      const slot = stageCounts[st]++;

      let el = bagNodes.get(bag.id);
      if (!el) {
        el = document.createElement("div");
        el.className = "belt-suitcase";
        el.innerHTML = `
          <div class="sc-handle"></div>
          <div class="sc-box">
            <span class="sc-id"></span>
            <span class="sc-name"></span>
          </div>
          <div class="sc-wheels"><i></i><i></i></div>
        `;
        el.style.left = "16%";
        el.style.bottom = "76px";
        el.addEventListener("click", () => {
          selectedBagId = bag.id;
          render(state);
        });
        layer.appendChild(el);
        bagNodes.set(bag.id, el);
        void el.offsetWidth;
      }

      let cls = bag.type.toLowerCase();
      if (bag.isHeld) cls = "held";
      else if (bag.isDelivered) cls = "delivered";

      el.className = `belt-suitcase ${cls}${bag.id === selectedBagId ? " selected" : ""}`;
      el.querySelector(".sc-id").textContent = bag.id;
      el.querySelector(".sc-name").textContent = bag.passenger.split(" ")[0];
      el.title = `${bag.id} | ${bag.passenger} (${bag.flight})\nCheckpoint: ${bag.currentCheckpoint}\n${bag.handlingNotes}`;

      const baseX = STAGE_X[st] ?? 21.8;
      const baseBottom = STAGE_BOTTOM[st] ?? 76;
      const offsetX = (slot % 2 === 0 ? 1 : -1) * Math.floor((slot + 1) / 2) * 1.6;
      const offsetY = slot * 40;

      el.style.left = `${baseX + offsetX}%`;
      el.style.bottom = `${baseBottom + offsetY}px`;
      el.style.zIndex = String(10 + slot + (bag.id === selectedBagId ? 20 : 0));
    });
  }

  function renderTable() {
    const tbody = $("bagsTableBody");
    if (!state.bags.length) {
      tbody.innerHTML =
        '<tr class="empty-row"><td colspan="8">No bags checked in yet. Use the form or click Sample Bags.</td></tr>';
      return;
    }

    tbody.innerHTML = "";
    state.bags.forEach((bag) => {
      const tr = document.createElement("tr");
      if (bag.id === selectedBagId) tr.classList.add("selected");

      const tagsHtml = bag.tags.length
        ? bag.tags.map((t) => `<span class="mini-tag ${t}">${t}</span>`).join("")
        : '<span class="muted-text">None</span>';

      let stCls = "st-checked";
      if (bag.isDelivered) stCls = "st-delivered";
      else if (bag.isHeld) stCls = "st-held";
      else if (bag.status === "In Transit") stCls = "st-transit";

      tr.innerHTML = `
        <td><strong>${bag.id}</strong></td>
        <td>${bag.passenger}</td>
        <td>${bag.flight}</td>
        <td>${bag.type}</td>
        <td>${tagsHtml}</td>
        <td>${bag.strategy}</td>
        <td>${bag.currentCheckpoint}</td>
        <td><span class="status-badge ${stCls}">${bag.status}</span></td>
      `;
      tr.addEventListener("click", () => {
        selectedBagId = bag.id;
        render(state);
      });
      tbody.appendChild(tr);
    });
  }

  function renderNotifications() {
    const feed = $("notifFeed");
    const list = state.notifications || [];
    if (!list.length) {
      feed.innerHTML = '<div class="notif-empty">No events recorded yet.</div>';
      lastNotifCount = 0;
      return;
    }

    if (list.length > lastNotifCount && lastNotifCount > 0) {
      const newest = list[list.length - 1];
      showToast(`${newest.bagId} (${newest.passenger}) at ${newest.checkpoint}: ${newest.message}`);
    }
    lastNotifCount = list.length;

    feed.innerHTML = "";
    [...list].reverse().forEach((n) => {
      const div = document.createElement("div");
      let cls = "";
      if (n.message.toLowerCase().includes("held")) cls = "held";
      else if (n.message.toLowerCase().includes("carousel")) cls = "delivered";
      div.className = `notif-item ${cls}`;
      div.innerHTML = `
        <div class="notif-meta">
          <strong>${n.passenger} (${n.flight}) - ${n.bagId}</strong>
          <span>${n.timestamp}</span>
        </div>
        <div><strong>${n.checkpoint}:</strong> ${n.message}</div>
      `;
      feed.appendChild(div);
    });
  }

  async function performDropLuggage() {
    const actor = $("passengerActor");
    const bagEl = $("draggableBag");
    const flash = $("scannerFlash");

    actor.classList.add("dropping");
    bagEl.classList.add("dropped-anim");

    const payload = {
      passenger: $("inpPassenger").value.trim() || "Omar Adel",
      flight: $("inpFlight").value.trim() || "MS-402",
      type: selectedBagType,
      weight: parseFloat($("inpWeight").value) || 18.5,
      priority: $("chkPriority").checked,
      fragile: $("chkFragile").checked,
      hold: $("chkHold").checked,
    };

    setTimeout(() => {
      flash.classList.remove("flash");
      void flash.offsetWidth;
      flash.classList.add("flash");
    }, 160);

    try {
      const res = await api("/api/checkin", "POST", payload);
      selectedBagId = res.bagId;
      render(res.state);
    } finally {
      setTimeout(() => {
        actor.classList.remove("dropping");
        bagEl.classList.remove("dropped-anim");
      }, 340);
    }
  }

  function closeAllDropdowns(exceptId = null) {
    document.querySelectorAll(".custom-dropdown").forEach((dd) => {
      if (dd.id === exceptId) return;
      const menu = dd.querySelector(".dropdown-menu");
      const trig = dd.querySelector(".dropdown-trigger");
      if (menu) menu.classList.add("hidden");
      if (trig) {
        trig.classList.remove("open");
        trig.setAttribute("aria-expanded", "false");
      }
    });
  }

  function setSingleDropdownValue(menuId, summaryId, value) {
    const menu = $(menuId);
    if (!menu) return;
    menu.querySelectorAll(".dropdown-option").forEach((opt) => {
      const match = opt.dataset.value === value;
      opt.classList.toggle("selected", match);
      if (match && $(summaryId)) {
        $(summaryId).textContent = opt.dataset.label;
      }
    });
  }

  function setupDropdowns() {
    document.querySelectorAll(".custom-dropdown").forEach((dd) => {
      const trigger = dd.querySelector(".dropdown-trigger");
      const menu = dd.querySelector(".dropdown-menu");

      trigger.addEventListener("click", (e) => {
        e.stopPropagation();
        const willOpen = menu.classList.contains("hidden");
        closeAllDropdowns(dd.id);
        menu.classList.toggle("hidden", !willOpen);
        trigger.classList.toggle("open", willOpen);
        trigger.setAttribute("aria-expanded", String(willOpen));
      });
    });

    $("tagsMenu").addEventListener("click", (e) => e.stopPropagation());

    $("typeMenu").querySelectorAll(".dropdown-option").forEach((opt) => {
      opt.addEventListener("click", () => {
        selectedBagType = opt.dataset.value;
        setSingleDropdownValue("typeMenu", "typeSummary", selectedBagType);
        updateBagPreview();
        closeAllDropdowns();
      });
    });

    $("strategyMenu").querySelectorAll(".dropdown-option").forEach((opt) => {
      opt.addEventListener("click", async () => {
        const strat = opt.dataset.value;
        setSingleDropdownValue("strategyMenu", "strategySummary", strat);
        $("strategyHint").textContent = STRATEGY_HINTS[strat] || "";
        closeAllDropdowns();
        const st = await api("/api/strategy", "POST", { strategy: strat });
        render(st);
        showToast(`Routing mode updated: ${st.strategy}`);
      });
    });

    document.addEventListener("click", () => closeAllDropdowns());
  }

  function setupDragAndDrop() {
    const bagEl = $("draggableBag");
    const dropZone = $("station-0");

    bagEl.addEventListener("dragstart", (e) => {
      bagEl.classList.add("dragging");
      e.dataTransfer.setData("text/plain", "skybag-drop");
      e.dataTransfer.effectAllowed = "move";
    });
    bagEl.addEventListener("dragend", () => {
      bagEl.classList.remove("dragging");
      dropZone.classList.remove("drag-over");
    });

    dropZone.addEventListener("dragover", (e) => {
      e.preventDefault();
      e.dataTransfer.dropEffect = "move";
      dropZone.classList.add("drag-over");
    });
    dropZone.addEventListener("dragleave", () => dropZone.classList.remove("drag-over"));
    dropZone.addEventListener("drop", (e) => {
      e.preventDefault();
      dropZone.classList.remove("drag-over");
      performDropLuggage();
    });
  }

  function stopAutoRun() {
    if (autoTimer) {
      clearInterval(autoTimer);
      autoTimer = null;
      $("btnAuto").textContent = "Auto Advance";
      $("btnAuto").classList.remove("running");
    }
  }

  ["inpPassenger", "inpFlight", "inpWeight", "chkPriority", "chkFragile", "chkHold"].forEach((id) => {
    $(id).addEventListener("input", updateBagPreview);
    $(id).addEventListener("change", updateBagPreview);
  });

  $("btnDropLuggage").addEventListener("click", performDropLuggage);

  $("btnDemo").addEventListener("click", async () => {
    const st = await api("/api/demo", "POST");
    if (st.bags.length) selectedBagId = st.bags[st.bags.length - 1].id;
    render(st);
  });

  $("btnStep").addEventListener("click", async () => {
    const res = await api("/api/step", "POST", {});
    render(res.state);
  });

  $("btnAuto").addEventListener("click", () => {
    if (autoTimer) {
      stopAutoRun();
      return;
    }
    $("btnAuto").textContent = "Stop";
    $("btnAuto").classList.add("running");
    autoTimer = setInterval(async () => {
      const res = await api("/api/step", "POST", {});
      render(res.state);
      if (res.moved === 0) {
        stopAutoRun();
      }
    }, 1250);
  });

  $("btnClearHold").addEventListener("click", async () => {
    const res = await api("/api/clear-hold", "POST", { bagId: selectedBagId || "" });
    render(res.state);
    if (!res.cleared) {
      showToast("No bag is currently held at Security Screening.");
    }
  });

  $("btnReport").addEventListener("click", async () => {
    const txt = await api("/api/report", "GET");
    $("reportContent").textContent = txt;
    $("reportModal").classList.remove("hidden");
  });

  $("btnCloseReport").addEventListener("click", () => $("reportModal").classList.add("hidden"));
  $("btnCloseReport2").addEventListener("click", () => $("reportModal").classList.add("hidden"));

  $("btnDownloadReport").addEventListener("click", () => {
    const blob = new Blob([$("reportContent").textContent], { type: "text/plain" });
    const a = document.createElement("a");
    a.href = URL.createObjectURL(blob);
    a.download = "SkyBag_Journey_Report.txt";
    a.click();
    URL.revokeObjectURL(a.href);
  });

  $("btnReset").addEventListener("click", async () => {
    stopAutoRun();
    selectedBagId = null;
    const st = await api("/api/reset", "POST");
    render(st);
  });

  setupDropdowns();
  setupDragAndDrop();
  updateBagPreview();
  api("/api/state").then(render).catch(console.error);
})();
