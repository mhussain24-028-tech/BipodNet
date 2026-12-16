(() => {
  const SERVICE_UUID = "4fafc201-1fb5-459e-8fcc-c5c9c331914b";
  const CHAR_UUID    = "beb5483e-36e1-4688-b7f5-ea07361b26a8";

  // Crisp inline SVG icons (zero OS emoji mismatch)
  const SVG = {
    hops:  `<svg class="ico" viewBox="0 0 24 24"><path d="M5 12.55a11 11 0 0 1 14.08 0"/><path d="M8.53 16.11a6 6 0 0 1 6.95 0"/><circle cx="12" cy="20" r="1"/></svg>`,
    rssi:  `<svg class="ico" viewBox="0 0 24 24"><path d="M2 20h.01"/><path d="M7 20v-4"/><path d="M12 20v-8"/><path d="M17 20V8"/><path d="M22 20V4"/></svg>`,
    water: `<svg class="ico" viewBox="0 0 24 24"><path d="M12 2.69l5.66 5.66a8 8 0 1 1-11.31 0z"/></svg>`,
    clock: `<svg class="ico" viewBox="0 0 24 24"><circle cx="12" cy="12" r="10"/><polyline points="12 6 12 12 16 14"/></svg>`,
    vol:   `<svg class="ico" viewBox="0 0 24 24"><polygon points="11 5 6 9 2 9 2 15 6 15 11 19 11 5"/><path d="M15.54 8.46a5 5 0 0 1 0 7.07"/></svg>`
  };

  // Offline Village Registry (includes phonetic speech variants for Assamese fallback)
  const REGISTRY = {
    101: {
      as: {
        name: "ৰমেশ দাস (ঘৰ #১০১)",
        loc: "৩ নং ৱাৰ্ড, নদীৰ পাৰ • ৪ জন (১ জন বয়োজ্যেষ্ঠ)",
        say_hi: "रमेश दास, घोर नंबर एक सौ एक।",
        say_en: "Ramesh Das, Ghor number one zero one."
      },
      hi: { name: "रमेश दास (घर #101)", loc: "वार्ड 3, नदी किनारा • 4 लोग (1 बुजुर्ग)" },
      en: { name: "Ramesh Das (House #101)", loc: "Ward 3, Riverbank • 4 members (1 elderly)" }
    },
    102: {
      as: {
        name: "বিমলা কলিতা (ঘৰ #১০২)",
        loc: "৩ নং ৱাৰ্ড, নামনি পথ • ৩ জন সদস্য",
        say_hi: "बिमला कलिता, घोर नंबर एक सौ दुइ।",
        say_en: "Bimala Kalita, Ghor number one zero two."
      },
      hi: { name: "बिमला कलिता (घर #102)", loc: "वार्ड 3, निचली गली • 3 सदस्य" },
      en: { name: "Bimala Kalita (House #102)", loc: "Ward 3, Lower Lane • 3 members" }
    }
  };

  const I18N = {
    as: {
      title: "বিপদনেট (BIPODNET)",
      online: "অনলাইন • ৪জি",
      offline: "অফলাইন • ব্লুটুথ",
      connectBtn: "ন'ড-C সংযোগ কৰক",
      connectedBtn: "সংযুক্ত",
      gwWait: "ব্লুটুথ: সংযোগ হোৱা নাই",
      gwOk: "ব্লুটুথ: BIPODNET-GW সংযুক্ত",
      voiceOn: "মাত: চালু",
      voiceOff: "মাত: বন্ধ",
      syncNow: "এতিয়াই চিংক কৰক",
      pending: (n) => `${n} টা বাৰ্তা চিংক হ'বলৈ বাকী (অফলাইন সুৰক্ষিত)`,
      allSynced: "সকলো তথ্য ক্লাউডত সুৰক্ষিতভাৱে জমা হৈছে",
      ktotal: "মুঠ SOS", kactive: "সক্ৰিয়", kdone: "উদ্ধাৰ", khops: "মাল্টি-হপ",
      queueHead: "জৰুৰীকালীন উদ্ধাৰ তালিকা (অগ্ৰাধিকাৰ অনুসৰি)",
      empty: "কোনো জৰুৰীকালীন সংকেত নাই। Node C সংযোগ কৰক বা বুটাম টিপক।",
      cloudHead: "ক্লাউড উদ্ধাৰ কেন্দ্ৰ (ASDMA চিংক)",
      footNote: "ইণ্টাৰনেট নোহোৱাকৈ (Airplane Mode + Bluetooth) সম্পূৰ্ণ কাম কৰে",
      speakBtn: "শুনক",
      dispatchBtn: "উদ্ধাৰকাৰী দল পঠিওৱা হ'ল (Dispatch)",
      rescueBtn: "উদ্ধাৰ সম্পূৰ্ণ হ'ল বুলি চিহ্নিত কৰক",
      doneTag: "উদ্ধাৰ সম্পূৰ্ণ",
      syncedTag: "চিংক হ'ল",
      queuedTag: "অফলাইন জমা",
      sevCrit: "অতি জৰুৰী",
      sevHigh: "জৰুৰী",
      types: {
        1: {
          label: "নাও লাগে / আবদ্ধ",
          act: "তৎক্ষণাৎ উদ্ধাৰকাৰী নাও পঠাওক আৰু পৰিয়ালটোক ওখ ঠাইলৈ আনক।",
          say_hi: "जरूरीकालीन संकेत। नाओ लागे। तत्क्षणात उद्धारकारी नाओ पठाओक आरु परियालटोक ओख ठाइलै आनक।",
          say_en: "Emergency alert. Naao laage. Send rescue boat immediately."
        },
        2: {
          label: "চিকিৎসা জৰুৰীকালীন",
          act: "আশা কৰ্মী বা প্ৰাথমিক চিকিৎসা দল তৎক্ষণাৎ পঠাওক।",
          say_hi: "चिकित्सा जरूरीकालीन। आशा कर्मी बा प्राथमिक चिकित्सा दल तत्क्षणात पठाओक।",
          say_en: "Medical emergency. Send ASHA worker or first aid team immediately."
        },
        3: {
          label: "বানপানী সোমাইছে (স্বয়ংক্ৰিয়)",
          act: "ঘৰৰ ভিতৰত পানী বাঢ়িছে। তৎক্ষণাৎ নাও পঠাওক, বয়োজ্যেষ্ঠসকলক প্ৰথমে উলিয়াওক।",
          say_hi: "बानपानी सोमाइसे। घोरर भितरत पानी बाढ़िसे। तत्क्षणात नाओ पठाओक, बयोज्येष्ठ सकलक प्रथमे उलियाओक।",
          say_en: "Baanpaani xomaaise. Water rising inside home. Dispatch rescue boat now."
        },
        4: {
          label: "সুৰক্ষিত আছে",
          act: "পৰিয়ালটো বৰ্তমান সুৰক্ষিত বুলি জনাইছে।",
          say_hi: "परियालटो बर्तमान सुरक्षित बुलि जनाइसे।",
          say_en: "Family confirmed safe."
        }
      },
      ttsLang: "as-IN"
    },
    hi: {
      title: "बिपदनेट (BIPODNET)",
      online: "ऑनलाइन • 4G",
      offline: "ऑफ़लाइन • ब्लूटूथ",
      connectBtn: "नोड-C जोड़ें",
      connectedBtn: "जुड़ा हुआ",
      gwWait: "ब्लूटूथ: जुड़ा नहीं है",
      gwOk: "ब्लूटूथ: BIPODNET-GW जुड़ा हुआ है",
      voiceOn: "आवाज़: चालू",
      voiceOff: "आवाज़: बंद",
      syncNow: "अभी सिंक करें",
      pending: (n) => `${n} अलर्ट सिंक बाकी (ऑफ़लाइन सुरक्षित)`,
      allSynced: "सारा डेटा क्लाउड पर सुरक्षित सिंक हो गया",
      ktotal: "कुल SOS", kactive: "सक्रिय", kdone: "बचाव", khops: "मल्टी-हॉप",
      queueHead: "आपातकालीन बचाव सूची (प्राथमिकता अनुसार)",
      empty: "अभी कोई SOS नहीं है। नोड-C जोड़ें या SOS बटन दबाएँ।",
      cloudHead: "क्लाउड राहत केंद्र (ASDMA सिंक)",
      footNote: "बिना इंटरनेट (Airplane Mode + Bluetooth) के पूरा काम करता है",
      speakBtn: "सुनें",
      dispatchBtn: "बचाव दल भेजा गया (Dispatch)",
      rescueBtn: "बचाव पूरा हुआ चिन्हित करें",
      doneTag: "बचाव पूरा",
      syncedTag: "सिंक हो गया",
      queuedTag: "ऑफ़लाइन सेव",
      sevCrit: "अति गंभीर",
      sevHigh: "गंभीर",
      types: {
        1: { label: "नाव चाहिए / फँसे हैं", act: "तुरंत बचाव नाव भेजें और परिवार को ऊँची जगह ले जाएँ।" },
        2: { label: "मेडिकल इमरजेंसी", act: "तुरंत आशा कार्यकर्ता या प्राथमिक चिकित्सा टीम भेजें।" },
        3: { label: "घर में बाढ़ का पानी (ऑटो अलर्ट)", act: "घर में पानी घुस गया है। तुरंत नाव भेजें, बुजुर्गों को पहले निकालें।" },
        4: { label: "सुरक्षित हैं", act: "परिवार ने सुरक्षित होने की सूचना दी है।" }
      },
      ttsLang: "hi-IN"
    },
    en: {
      title: "BIPODNET Mesh",
      online: "ONLINE • 4G",
      offline: "OFFLINE • BLE",
      connectBtn: "Connect Node C",
      connectedBtn: "Connected",
      gwWait: "BLE: Not connected",
      gwOk: "BLE: Linked to BIPODNET-GW",
      voiceOn: "Voice: ON",
      voiceOff: "Voice: OFF",
      syncNow: "Sync Now",
      pending: (n) => `${n} events queued offline in IndexedDB`,
      allSynced: "All emergency records synced to Relief HQ",
      ktotal: "Total SOS", kactive: "Active", kdone: "Responded", khops: "Multi-Hop",
      queueHead: "Priority Emergency Triage Queue",
      empty: "No active alerts. Connect Node C or trigger an SOS.",
      cloudHead: "Cloud Relief HQ (ASDMA Sync)",
      footNote: "Operates 100% offline in Airplane Mode + Bluetooth",
      speakBtn: "Speak",
      dispatchBtn: "Dispatch Boat / Team",
      rescueBtn: "Mark Rescued",
      doneTag: "RESCUED",
      syncedTag: "Synced",
      queuedTag: "Offline Queue",
      sevCrit: "CRITICAL",
      sevHigh: "HIGH",
      types: {
        1: { label: "BOAT NEEDED / TRAPPED", act: "Dispatch rescue boat immediately and evacuate family to high ground." },
        2: { label: "MEDICAL EMERGENCY", act: "Send ASHA worker or nearest first-aid responder immediately." },
        3: { label: "AUTO FLOOD WATER RISING", act: "Water sensor triggered inside home. Send boat immediately and prioritize elderly." },
        4: { label: "MARKED SAFE", act: "Household confirmed safe." }
      },
      ttsLang: "en-IN"
    }
  };

  let lang = localStorage.getItem("bp_lang") || "as";
  let voiceOn = true;
  let bleDevice = null;
  let db = null;
  let alerts = [];
  let cachedVoices = [];
  let speakTimer = null;

  const $ = (id) => document.getElementById(id);

  function loadVoices() {
    if ("speechSynthesis" in window) {
      cachedVoices = window.speechSynthesis.getVoices() || [];
    }
  }
  if ("speechSynthesis" in window) {
    loadVoices();
    window.speechSynthesis.onvoiceschanged = loadVoices;
  }

  function playSiren() {
    try {
      const Ctx = window.AudioContext || window.webkitAudioContext;
      const ctx = new Ctx();
      [0, 0.2, 0.4].forEach((offset, i) => {
        const osc = ctx.createOscillator();
        const gain = ctx.createGain();
        osc.type = "triangle";
        osc.frequency.value = i % 2 === 0 ? 1050 : 1480;
        gain.gain.value = 0.2;
        osc.connect(gain);
        gain.connect(ctx.destination);
        osc.start(ctx.currentTime + offset);
        osc.stop(ctx.currentTime + offset + 0.14);
      });
    } catch (_) {}
  }

  // 4-tier speech resolver so Assamese reads clearly even without an as-IN OS voice pack
  function buildSpeechPlan(a) {
    const t = I18N[lang];
    const house = (REGISTRY[a.src_node] && REGISTRY[a.src_node][lang]) || {
      name: `House ${a.src_node}`, loc: "",
      say_hi: `घोर नंबर ${a.src_node}।`,
      say_en: `House ${a.src_node}.`
    };
    const info = t.types[a.alert_type] || t.types[1];
    const voices = cachedVoices.length ? cachedVoices : (window.speechSynthesis ? window.speechSynthesis.getVoices() : []);
    const findVoice = (prefix) => voices.find((v) => v.lang.toLowerCase().startsWith(prefix));

    if (lang === "as") {
      const nativeAs = findVoice("as");
      if (nativeAs) {
        return { voice: nativeAs, lang: nativeAs.lang, text: `${info.label}। ${house.name}। ${info.act}` };
      }
      const bnVoice = findVoice("bn");
      if (bnVoice) {
        // Convert Assamese-specific ৰ/ৱ to Bengali র/ব ONLY for speech synthesis pronunciation
        const rawAs = `${info.label}। ${house.name.replace(/[()#]/g, " ")}। ${info.act}`;
        const bnSafe = rawAs.replace(/ৰ/g, "র").replace(/ৱ/g, "ব");
        return { voice: bnVoice, lang: bnVoice.lang, text: bnSafe };
      }
      const hiVoice = findVoice("hi");
      if (hiVoice) {
        return {
          voice: hiVoice,
          lang: hiVoice.lang,
          text: `${house.say_hi || `घोर नंबर ${a.src_node}।`} ${info.say_hi || info.act}`
        };
      }
      const enVoice = findVoice("en-in") || findVoice("en");
      return {
        voice: enVoice || null,
        lang: enVoice ? enVoice.lang : "en-IN",
        text: `${house.say_en || `House ${a.src_node}.`} ${info.say_en || info.act}`
      };
    }

    if (lang === "hi") {
      const hiVoice = findVoice("hi") || findVoice("en-in") || findVoice("en");
      return {
        voice: hiVoice || null,
        lang: hiVoice ? hiVoice.lang : "hi-IN",
        text: `${info.label}। ${house.name.replace(/[()#]/g, " ")}। ${info.act}`
      };
    }

    const enVoice = findVoice("en-in") || findVoice("en");
    return {
      voice: enVoice || null,
      lang: enVoice ? enVoice.lang : "en-IN",
      text: `${info.label}. ${house.name}. ${info.act}`
    };
  }

  function speakAlert(a) {
    if (!voiceOn) return;
    playSiren();
    const plan = buildSpeechPlan(a);
    $("live-announcer").textContent = plan.text;

    if ("speechSynthesis" in window) {
      if (speakTimer) clearTimeout(speakTimer);
      window.speechSynthesis.cancel();
      // Wait 620ms so the 3-beep siren finishes before speech starts
      speakTimer = setTimeout(() => {
        const u = new SpeechSynthesisUtterance(plan.text);
        if (plan.voice) u.voice = plan.voice;
        u.lang = plan.lang;
        u.rate = 0.92;
        u.pitch = 1.0;
        window.speechSynthesis.speak(u);
      }, 620);
    }
  }

  function openDB() {
    return new Promise((resolve, reject) => {
      const req = indexedDB.open("bipodnet_db", 1);
      req.onupgradeneeded = (e) => {
        const d = e.target.result;
        if (!d.objectStoreNames.contains("alerts")) {
          d.createObjectStore("alerts", { keyPath: "id" });
        }
      };
      req.onsuccess = () => resolve(req.result);
      req.onerror = () => reject(req.error);
    });
  }

  function dbGetAll() {
    return new Promise((resolve) => {
      const tx = db.transaction("alerts", "readonly");
      const req = tx.objectStore("alerts").getAll();
      req.onsuccess = () => resolve(req.result || []);
    });
  }

  function dbPut(item) {
    return new Promise((resolve) => {
      const tx = db.transaction("alerts", "readwrite");
      tx.objectStore("alerts").put(item);
      tx.oncomplete = () => resolve();
    });
  }

  function dbClear() {
    return new Promise((resolve) => {
      const tx = db.transaction("alerts", "readwrite");
      tx.objectStore("alerts").clear();
      tx.oncomplete = () => resolve();
    });
  }

  async function ingestPacket(pkt) {
    const id = `${pkt.src}-${pkt.id}`;
    if (alerts.find((a) => a.id === id)) return;

    const now = Date.now();
    const record = {
      id,
      src_node: Number(pkt.src) || 101,
      alert_type: Number(pkt.type) || 1,
      hops: Number(pkt.hops) || 1,
      water_pct: Number(pkt.w) || 0,
      rssi: Number(pkt.rssi) || -65,
      status: "ACTIVE",
      created_at: now,
      updated_at: now,
      lang,
      synced: false
    };

    await dbPut(record);
    alerts.unshift(record);
    render();
    speakAlert(record);
    if (navigator.onLine) syncToCloud();
  }

  async function advanceStatus(id) {
    const item = alerts.find((a) => a.id === id);
    if (!item) return;
    item.status = item.status === "ACTIVE" ? "DISPATCHED" : "RESCUED";
    item.updated_at = Date.now();
    item.synced = false;
    await dbPut(item);
    render();
    if (navigator.onLine) syncToCloud();
  }

  async function syncToCloud() {
    if (!navigator.onLine) {
      updateNetBadge();
      return;
    }
    const pending = alerts.filter((a) => !a.synced);
    if (pending.length > 0) {
      try {
        const res = await fetch("/api/sync", {
          method: "POST",
          headers: { "Content-Type": "application/json" },
          body: JSON.stringify({ alerts: pending })
        });
        if (res.ok) {
          const data = await res.json();
          for (const sid of data.synced_ids || []) {
            const found = alerts.find((a) => a.id === sid);
            if (found) {
              found.synced = true;
              await dbPut(found);
            }
          }
          render();
        }
      } catch (_) {}
    }
    refreshCloudMetrics();
  }

  async function refreshCloudMetrics() {
    if (!navigator.onLine) {
      $("cloud-badge").textContent = "OFFLINE";
      $("cloud-badge").className = "chip chip-off";
      return;
    }
    try {
      const res = await fetch("/api/metrics");
      if (!res.ok) return;
      const m = await res.json();
      $("cloud-badge").textContent = "LIVE SYNCED";
      $("cloud-badge").className = "chip chip-on";
      $("cloud-summary").textContent =
        `HQ Log: ${m.total_sos} SOS • ${m.multi_hop_count} multi-hop • Avg ${m.avg_hops} hops • Avg ${m.avg_rssi} dBm • ${m.responded} responded`;
    } catch (_) {
      $("cloud-badge").textContent = "RETRYING";
    }
  }

  async function connectBLE() {
    if (!navigator.bluetooth) {
      alert("Web Bluetooth requires Chrome or Edge over HTTPS (or localhost).");
      return;
    }
    try {
      bleDevice = await navigator.bluetooth.requestDevice({
        filters: [{ namePrefix: "BIPODNET" }],
        optionalServices: [SERVICE_UUID]
      });
      bleDevice.addEventListener("gattserverdisconnected", () => render());
      const server = await bleDevice.gatt.connect();
      const service = await server.getPrimaryService(SERVICE_UUID);
      const char = await service.getCharacteristic(CHAR_UUID);
      await char.startNotifications();
      char.addEventListener("characteristicvaluechanged", (e) => {
        const raw = new TextDecoder().decode(e.target.value);
        try {
          const pkt = JSON.parse(raw);
          if (pkt && pkt.id) ingestPacket(pkt);
        } catch (_) {}
      });
      render();
    } catch (err) {
      console.error("BLE error:", err);
    }
  }

  function prioRank(a) {
    if (a.status === "RESCUED") return 99;
    if (a.status === "DISPATCHED") return 50;
    if (a.alert_type === 3 || a.alert_type === 1) return 1;
    if (a.alert_type === 2) return 2;
    return 10;
  }

  function updateNetBadge() {
    const t = I18N[lang];
    const badge = $("net-badge");
    if (navigator.onLine) {
      badge.textContent = t.online;
      badge.className = "chip chip-on";
    } else {
      badge.textContent = t.offline;
      badge.className = "chip chip-off";
    }
  }

  function render() {
    const t = I18N[lang];
    const isLinked = Boolean(bleDevice && bleDevice.gatt && bleDevice.gatt.connected);
    document.documentElement.lang = lang;
    $("t-title").textContent = t.title;
    $("btn-ble").textContent = isLinked ? t.connectedBtn : t.connectBtn;
    $("btn-ble").classList.toggle("is-connected", isLinked);
    $("gw-status").textContent = isLinked ? t.gwOk : t.gwWait;
    $("btn-voice-toggle").textContent = voiceOn ? t.voiceOn : t.voiceOff;
    $("btn-sync").textContent = t.syncNow;
    $("t-ktotal").textContent = t.ktotal;
    $("t-kactive").textContent = t.kactive;
    $("t-kdone").textContent = t.kdone;
    $("t-khops").textContent = t.khops;
    $("t-queue-head").textContent = t.queueHead;
    $("t-cloud-head").textContent = t.cloudHead;
    $("t-foot-note").textContent = t.footNote;

    document.querySelectorAll("[data-lang]").forEach((b) => {
      b.classList.toggle("active", b.dataset.lang === lang);
    });

    updateNetBadge();

    const pendingCount = alerts.filter((a) => !a.synced).length;
    $("sync-status").textContent = pendingCount > 0 ? t.pending(pendingCount) : t.allSynced;

    $("k-total").textContent = alerts.length;
    $("k-active").textContent = alerts.filter((a) => a.status === "ACTIVE").length;
    $("k-done").textContent = alerts.filter((a) => a.status !== "ACTIVE").length;
    $("k-hops").textContent = alerts.filter((a) => a.hops >= 2).length;

    const list = $("queue-list");
    list.innerHTML = "";
    if (alerts.length === 0) {
      list.innerHTML = `<div class="empty">${t.empty}</div>`;
      return;
    }

    const sorted = [...alerts].sort((a, b) => prioRank(a) - prioRank(b) || b.created_at - a.created_at);

    sorted.forEach((a) => {
      const house = (REGISTRY[a.src_node] && REGISTRY[a.src_node][lang]) || {
        name: `House #${a.src_node}`, loc: "Village Node"
      };
      const info = t.types[a.alert_type] || t.types[1];
      const isCrit = a.alert_type === 1 || a.alert_type === 3;
      const isDone = a.status === "RESCUED";

      const card = document.createElement("article");
      card.className = `alert-card ${isDone ? "prio-done" : isCrit ? "prio-crit" : "prio-high"}`;

      const timeStr = new Date(a.created_at).toLocaleTimeString([], { hour: "2-digit", minute: "2-digit", second: "2-digit" });
      const sevBadge = isDone
        ? `<span class="chip chip-done">${t.doneTag}</span>`
        : `<span class="chip ${isCrit ? "chip-crit" : "chip-high"}">${isCrit ? t.sevCrit : t.sevHigh}</span>`;
      const syncBadge = `<span class="chip ${a.synced ? "chip-on" : "chip-off"}">${a.synced ? t.syncedTag : t.queuedTag}</span>`;

      card.innerHTML = `
        <div class="alert-top">
          <div class="chip-row">${sevBadge}${syncBadge}</div>
          <button class="btn-speak" data-speak="${a.id}">${SVG.vol}<span>${t.speakBtn}</span></button>
        </div>
        <div class="alert-house">${house.name}</div>
        <div class="muted">${house.loc}</div>
        <div class="alert-action">
          <strong>${info.label}</strong>
          <span>${info.act}</span>
        </div>
        <div class="meta">
          <span class="meta-item">${SVG.hops} ${a.hops} Hops</span>
          <span class="meta-item">${SVG.rssi} ${a.rssi} dBm</span>
          ${a.water_pct > 0 ? `<span class="meta-item">${SVG.water} Water ${a.water_pct}%</span>` : ""}
          <span class="meta-item">${SVG.clock} ${timeStr}</span>
        </div>
        ${!isDone ? `<button class="btn-action ${a.status === "ACTIVE" ? "is-dispatch" : ""}" data-act="${a.id}">${a.status === "ACTIVE" ? t.dispatchBtn : t.rescueBtn}</button>` : ""}
      `;
      list.appendChild(card);
    });

    list.querySelectorAll("[data-speak]").forEach((btn) => {
      btn.addEventListener("click", () => {
        const found = alerts.find((x) => x.id === btn.dataset.speak);
        if (found) speakAlert(found);
      });
    });
    list.querySelectorAll("[data-act]").forEach((btn) => {
      btn.addEventListener("click", () => advanceStatus(btn.dataset.act));
    });
  }

  async function init() {
    if ("serviceWorker" in navigator) {
      navigator.serviceWorker.register("/sw.js").catch(() => {});
    }
    db = await openDB();
    alerts = await dbGetAll();
    render();

    document.querySelectorAll("[data-lang]").forEach((btn) => {
      btn.addEventListener("click", () => {
        lang = btn.dataset.lang;
        localStorage.setItem("bp_lang", lang);
        render();
      });
    });

    $("btn-large").addEventListener("click", (e) => {
      const on = document.body.classList.toggle("large-mode");
      e.target.setAttribute("aria-pressed", String(on));
      e.target.classList.toggle("active", on);
    });

    $("btn-voice-toggle").addEventListener("click", (e) => {
      voiceOn = !voiceOn;
      e.target.setAttribute("aria-pressed", String(voiceOn));
      render();
    });

    $("btn-ble").addEventListener("click", connectBLE);
    $("btn-sync").addEventListener("click", syncToCloud);

    $("sim-water").addEventListener("click", () =>
      ingestPacket({ id: Date.now() % 100000, src: 101, type: 3, hops: 2, w: 86, rssi: -54 })
    );
    $("sim-med").addEventListener("click", () =>
      ingestPacket({ id: Date.now() % 100000, src: 102, type: 2, hops: 1, w: 0, rssi: -47 })
    );
    $("btn-clear-local").addEventListener("click", async () => {
      await dbClear();
      alerts = [];
      render();
    });

    window.addEventListener("online", () => { updateNetBadge(); syncToCloud(); });
    window.addEventListener("offline", updateNetBadge);
    setInterval(() => { if (navigator.onLine) syncToCloud(); }, 20000);
    if (navigator.onLine) refreshCloudMetrics();
  }

  init();
})();