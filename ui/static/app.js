(() => {
  const state = {
    patients: [],
    doctors: [],
    appointments: [],
    status: { hasUndo: false, nextEmergency: null, nextWalkIn: null },
  };

  function showToast(message, type = "success") {
    const region = document.getElementById("toast-region");
    const toast = document.createElement("div");
    toast.className = `toast ${type === "error" ? "is-error" : "is-success"}`;
    toast.textContent = message;
    region.appendChild(toast);
    window.setTimeout(() => {
      toast.remove();
    }, 4200);
  }

  async function apiRequest(url, options = {}) {
    const res = await fetch(url, {
      headers: { "Content-Type": "application/json", ...(options.headers || {}) },
      ...options,
    });
    const payload = await res.json();
    if (!res.ok || !payload.ok) {
      throw new Error(payload.error || "Request failed");
    }
    return payload.data;
  }

  function severityBadgeClass(sev) {
    const num = Number(sev);
    if (num === 1) return "badge-critical";
    if (num === 2 || num === 3) return "badge-urgent";
    return "badge-minor";
  }

  function severityLabel(sev) {
    const labels = {
      1: "1 · Critical",
      2: "2 · Urgent",
      3: "3 · Moderate",
      4: "4 · Standard",
      5: "5 · Minor",
    };
    return labels[Number(sev)] || String(sev);
  }

  function formatDate(yyyymmdd) {
    const s = String(yyyymmdd || "");
    if (s.length !== 8) return s;
    return `${s.slice(0, 4)}-${s.slice(4, 6)}-${s.slice(6, 8)}`;
  }

  function formatTime(hhmm) {
    const s = String(hhmm ?? "").padStart(4, "0");
    if (s.length !== 4) return String(hhmm ?? "");
    return `${s.slice(0, 2)}:${s.slice(2, 4)}`;
  }

  function findPatientName(id) {
    const p = state.patients.find((item) => item.id === id);
    return p ? `${p.name} (#${id})` : `Patient #${id}`;
  }

  function findDoctorName(id) {
    const d = state.doctors.find((item) => item.id === id);
    return d ? `${d.name} (#${id})` : `Doctor #${id}`;
  }

  function renderStatus() {
    const emergVal = document.getElementById("status-emergency-val");
    const walkVal = document.getElementById("status-walkin-val");
    const undoBtn = document.getElementById("btn-undo");

    emergVal.replaceChildren();
    if (state.status.nextEmergency) {
      const ec = state.status.nextEmergency;
      const badge = document.createElement("span");
      badge.className = `badge ${severityBadgeClass(ec.severity)}`;
      badge.textContent = severityLabel(ec.severity);
      emergVal.appendChild(badge);
      emergVal.append(` ${findPatientName(ec.patientId)}`);
    } else {
      emergVal.textContent = "None waiting";
    }

    walkVal.textContent =
      state.status.nextWalkIn !== null && state.status.nextWalkIn !== undefined
        ? findPatientName(state.status.nextWalkIn)
        : "None waiting";

    undoBtn.disabled = !state.status.hasUndo;
  }

  function populateSelect(selectEl, items, emptyLabel, formatter) {
    const prev = selectEl.value;
    selectEl.replaceChildren();
    if (items.length === 0) {
      const opt = document.createElement("option");
      opt.value = "";
      opt.textContent = emptyLabel;
      selectEl.appendChild(opt);
      return;
    }
    items.forEach((item) => {
      const opt = document.createElement("option");
      opt.value = String(item.id);
      opt.textContent = formatter(item);
      selectEl.appendChild(opt);
    });
    if (prev && items.some((item) => String(item.id) === prev)) {
      selectEl.value = prev;
    }
  }

  function renderDropdowns() {
    const patFormatter = (p) => `#${p.id} — ${p.name}`;
    const docFormatter = (d) =>
      `#${d.id} — ${d.name} (${d.specialty}${d.isAvailable ? "" : ", Unavailable"})`;

    populateSelect(document.getElementById("emerg-patient"), state.patients, "No patients registered", patFormatter);
    populateSelect(document.getElementById("walkin-patient"), state.patients, "No patients registered", patFormatter);
    populateSelect(document.getElementById("appt-patient"), state.patients, "No patients registered", patFormatter);
    populateSelect(document.getElementById("appt-doctor"), state.doctors, "No doctors registered", docFormatter);

    const filterDoc = document.getElementById("filter-appt-doctor");
    const prevFilter = filterDoc.value;
    filterDoc.replaceChildren();
    const allOpt = document.createElement("option");
    allOpt.value = "";
    allOpt.textContent = "All doctors";
    filterDoc.appendChild(allOpt);
    state.doctors.forEach((d) => {
      const opt = document.createElement("option");
      opt.value = String(d.id);
      opt.textContent = `#${d.id} — ${d.name}`;
      filterDoc.appendChild(opt);
    });
    filterDoc.value = prevFilter;
  }

  function renderPatientsTable() {
    const tbody = document.getElementById("patients-tbody");
    const q = document.getElementById("search-patients").value.trim().toLowerCase();
    const filtered = state.patients.filter((p) => {
      if (!q) return true;
      return (
        String(p.id).includes(q) ||
        p.name.toLowerCase().includes(q) ||
        p.phone.toLowerCase().includes(q) ||
        p.nationalID.toLowerCase().includes(q) ||
        p.bloodType.toLowerCase().includes(q)
      );
    });

    tbody.replaceChildren();
    if (filtered.length === 0) {
      const tr = document.createElement("tr");
      const td = document.createElement("td");
      td.colSpan = 6;
      td.className = "empty-cell";
      td.textContent = state.patients.length === 0 ? "No patients registered." : "No matching patients.";
      tr.appendChild(td);
      tbody.appendChild(tr);
      return;
    }

    filtered.forEach((p) => {
      const tr = document.createElement("tr");
      [p.id, p.name, p.age, p.bloodType || "—", p.phone || "—", p.allergies || "None"].forEach((val) => {
        const td = document.createElement("td");
        td.textContent = String(val);
        tr.appendChild(td);
      });
      tbody.appendChild(tr);
    });
  }

  function renderDoctorsTable() {
    const tbody = document.getElementById("doctors-tbody");
    const q = document.getElementById("search-doctors").value.trim().toLowerCase();
    const filtered = state.doctors.filter((d) => {
      if (!q) return true;
      return (
        String(d.id).includes(q) ||
        d.name.toLowerCase().includes(q) ||
        d.specialty.toLowerCase().includes(q) ||
        d.roomNumber.toLowerCase().includes(q)
      );
    });

    tbody.replaceChildren();
    if (filtered.length === 0) {
      const tr = document.createElement("tr");
      const td = document.createElement("td");
      td.colSpan = 6;
      td.className = "empty-cell";
      td.textContent = state.doctors.length === 0 ? "No doctors registered." : "No matching doctors.";
      tr.appendChild(td);
      tbody.appendChild(tr);
      return;
    }

    filtered.forEach((d) => {
      const tr = document.createElement("tr");
      const shift = `${formatTime(d.shiftStart)}–${formatTime(d.shiftEnd)}`;
      [d.id, d.name, d.specialty, shift, d.roomNumber || "—"].forEach((val) => {
        const td = document.createElement("td");
        td.textContent = String(val);
        tr.appendChild(td);
      });
      const statusTd = document.createElement("td");
      const badge = document.createElement("span");
      badge.className = `badge ${d.isAvailable ? "badge-ok" : "badge-minor"}`;
      badge.textContent = d.isAvailable ? "Available" : "Unavailable";
      statusTd.appendChild(badge);
      tr.appendChild(statusTd);
      tbody.appendChild(tr);
    });
  }

  function renderAppointmentsTable() {
    const tbody = document.getElementById("appointments-tbody");
    tbody.replaceChildren();

    if (state.appointments.length === 0) {
      const tr = document.createElement("tr");
      const td = document.createElement("td");
      td.colSpan = 7;
      td.className = "empty-cell";
      td.textContent = "No appointments found.";
      tr.appendChild(td);
      tbody.appendChild(tr);
      return;
    }

    state.appointments.forEach((a) => {
      const tr = document.createElement("tr");
      const cells = [
        `#${a.appointmentId}`,
        formatDate(a.date),
        formatTime(a.timeSlot),
        findPatientName(a.patientId),
        findDoctorName(a.doctorId),
      ];
      cells.forEach((val) => {
        const td = document.createElement("td");
        td.textContent = String(val);
        tr.appendChild(td);
      });

      const statusTd = document.createElement("td");
      const badge = document.createElement("span");
      badge.className = `badge ${a.status === "Scheduled" ? "badge-accent" : "badge-minor"}`;
      badge.textContent = a.status;
      statusTd.appendChild(badge);
      tr.appendChild(statusTd);

      const actionTd = document.createElement("td");
      actionTd.className = "col-action";
      const cancelBtn = document.createElement("button");
      cancelBtn.type = "button";
      cancelBtn.className = "btn btn-danger-outline btn-sm";
      cancelBtn.textContent = "Cancel";
      cancelBtn.addEventListener("click", async () => {
        try {
          await apiRequest(`/api/appointments/${a.appointmentId}`, { method: "DELETE" });
          showToast(`Cancelled appointment #${a.appointmentId}.`);
          await refreshAll();
        } catch (err) {
          showToast(err.message, "error");
        }
      });
      actionTd.appendChild(cancelBtn);
      tr.appendChild(actionTd);
      tbody.appendChild(tr);
    });
  }

  async function refreshAppointments() {
    const docId = document.getElementById("filter-appt-doctor").value;
    const dateVal = document.getElementById("filter-appt-date").value.trim();
    const params = new URLSearchParams();
    if (docId) params.set("doctorId", docId);
    if (dateVal) params.set("date", dateVal);
    const qs = params.toString();
    state.appointments = await apiRequest(`/api/appointments${qs ? `?${qs}` : ""}`);
    renderAppointmentsTable();
  }

  async function refreshAll() {
    const [status, patients, doctors] = await Promise.all([
      apiRequest("/api/status"),
      apiRequest("/api/patients"),
      apiRequest("/api/doctors"),
    ]);
    state.status = status;
    state.patients = patients;
    state.doctors = doctors;
    renderDropdowns();
    renderStatus();
    renderPatientsTable();
    renderDoctorsTable();
    await refreshAppointments();
  }

  function setupTabs() {
    const tabs = Array.from(document.querySelectorAll(".tab-btn"));
    const panels = Array.from(document.querySelectorAll(".tab-panel"));

    function activateTab(tab) {
      const target = tab.dataset.tab;
      tabs.forEach((btn) => {
        const active = btn === tab;
        btn.classList.toggle("is-active", active);
        btn.setAttribute("aria-selected", active ? "true" : "false");
        btn.tabIndex = active ? 0 : -1;
      });
      panels.forEach((panel) => {
        panel.hidden = panel.id !== `panel-${target}`;
      });
    }

    tabs.forEach((tab, idx) => {
      tab.addEventListener("click", () => activateTab(tab));
      tab.addEventListener("keydown", (e) => {
        if (e.key === "ArrowRight") {
          const next = tabs[(idx + 1) % tabs.length];
          next.focus();
          activateTab(next);
        } else if (e.key === "ArrowLeft") {
          const prev = tabs[(idx - 1 + tabs.length) % tabs.length];
          prev.focus();
          activateTab(prev);
        }
      });
    });
  }

  function setDefaultDate() {
    const now = new Date();
    const y = now.getFullYear();
    const m = String(now.getMonth() + 1).padStart(2, "0");
    const d = String(now.getDate()).padStart(2, "0");
    document.getElementById("appt-date").value = `${y}${m}${d}`;
  }

  function bindEvents() {
    document.getElementById("btn-reload").addEventListener("click", async () => {
      try {
        await apiRequest("/api/reload", { method: "POST" });
        await refreshAll();
        showToast("Reloaded data from CSV files.");
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("btn-undo").addEventListener("click", async () => {
      try {
        await apiRequest("/api/undo", { method: "POST" });
        await refreshAll();
        showToast("Undid last appointment action.");
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("btn-call-next").addEventListener("click", async () => {
      const box = document.getElementById("last-called-box");
      try {
        const res = await apiRequest("/api/triage/call-next", { method: "POST" });
        box.classList.remove("is-empty");
        box.replaceChildren();
        const badge = document.createElement("span");
        if (res.source === "EMERGENCY") {
          badge.className = `badge ${severityBadgeClass(res.severity)}`;
          badge.textContent = `EMERGENCY · ${severityLabel(res.severity)}`;
          box.appendChild(badge);
          box.append(` ${findPatientName(res.patientId)} — ${res.chiefComplaint}`);
        } else {
          badge.className = "badge badge-accent";
          badge.textContent = "WALK-IN";
          box.appendChild(badge);
          box.append(` ${findPatientName(res.patientId)}`);
        }
        await refreshAll();
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("form-emergency").addEventListener("submit", async (e) => {
      e.preventDefault();
      const form = e.target;
      try {
        await apiRequest("/api/triage/emergency", {
          method: "POST",
          body: JSON.stringify({
            patientId: Number(form.patientId.value),
            severity: Number(form.severity.value),
            chiefComplaint: form.chiefComplaint.value.trim(),
          }),
        });
        form.chiefComplaint.value = "";
        await refreshAll();
        showToast("Emergency case queued.");
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("form-walkin").addEventListener("submit", async (e) => {
      e.preventDefault();
      const form = e.target;
      try {
        await apiRequest("/api/triage/walkin", {
          method: "POST",
          body: JSON.stringify({ patientId: Number(form.patientId.value) }),
        });
        await refreshAll();
        showToast("Walk-in patient added to queue.");
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("btn-suggest-slot").addEventListener("click", async () => {
      const doctorId = document.getElementById("appt-doctor").value;
      const dateVal = document.getElementById("appt-date").value;
      const desiredTime = document.getElementById("appt-time").value;
      if (!doctorId) {
        showToast("Register and select a doctor first.", "error");
        return;
      }
      try {
        const params = new URLSearchParams({ doctorId, date: dateVal, desiredTime });
        const res = await apiRequest(`/api/appointments/suggest?${params.toString()}`);
        document.getElementById("appt-time").value = res.suggestedSlot;
        showToast(`Suggested open slot: ${formatTime(res.suggestedSlot)}.`);
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("form-appointment").addEventListener("submit", async (e) => {
      e.preventDefault();
      const form = e.target;
      try {
        const res = await apiRequest("/api/appointments", {
          method: "POST",
          body: JSON.stringify({
            patientId: Number(form.patientId.value),
            doctorId: Number(form.doctorId.value),
            date: Number(form.date.value),
            timeSlot: Number(form.timeSlot.value),
          }),
        });
        await refreshAll();
        showToast(`Booked appointment #${res.appointmentId}.`);
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("filter-appt-doctor").addEventListener("change", () => {
      refreshAppointments().catch((err) => showToast(err.message, "error"));
    });
    document.getElementById("filter-appt-date").addEventListener("input", () => {
      refreshAppointments().catch((err) => showToast(err.message, "error"));
    });
    document.getElementById("btn-clear-appt-filters").addEventListener("click", () => {
      document.getElementById("filter-appt-doctor").value = "";
      document.getElementById("filter-appt-date").value = "";
      refreshAppointments().catch((err) => showToast(err.message, "error"));
    });

    document.getElementById("search-patients").addEventListener("input", renderPatientsTable);
    document.getElementById("search-doctors").addEventListener("input", renderDoctorsTable);

    document.getElementById("form-patient").addEventListener("submit", async (e) => {
      e.preventDefault();
      const form = e.target;
      try {
        await apiRequest("/api/patients", {
          method: "POST",
          body: JSON.stringify({
            id: Number(form.id.value),
            name: form.name.value.trim(),
            age: Number(form.age.value),
            phone: form.phone.value.trim(),
            nationalID: form.nationalID.value.trim(),
            bloodType: form.bloodType.value.trim(),
            allergies: form.allergies.value.trim() || "None",
          }),
        });
        form.reset();
        await refreshAll();
        showToast("Patient registered.");
      } catch (err) {
        showToast(err.message, "error");
      }
    });

    document.getElementById("form-doctor").addEventListener("submit", async (e) => {
      e.preventDefault();
      const form = e.target;
      try {
        await apiRequest("/api/doctors", {
          method: "POST",
          body: JSON.stringify({
            id: Number(form.id.value),
            name: form.name.value.trim(),
            specialty: form.specialty.value.trim(),
            isAvailable: form.isAvailable.checked,
            shiftStart: Number(form.shiftStart.value),
            shiftEnd: Number(form.shiftEnd.value),
            roomNumber: form.roomNumber.value.trim(),
          }),
        });
        form.reset();
        form.shiftStart.value = "900";
        form.shiftEnd.value = "1700";
        form.isAvailable.checked = true;
        await refreshAll();
        showToast("Doctor registered.");
      } catch (err) {
        showToast(err.message, "error");
      }
    });
  }

  document.addEventListener("DOMContentLoaded", () => {
    setupTabs();
    setDefaultDate();
    bindEvents();
    refreshAll().catch((err) => showToast(err.message, "error"));
  });
})();
