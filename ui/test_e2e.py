import json
import os
import shutil
import subprocess
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
UI_APP = REPO_ROOT / "ui" / "app.py"
TEST_DATA_DIR = REPO_ROOT / "build" / "test_ui_data"
BASE_URL = "http://127.0.0.1:5055"


def http_req(method: str, path: str, body: dict | None = None) -> tuple[int, dict | str]:
    data = None
    headers = {}
    if body is not None:
        data = json.dumps(body).encode("utf-8")
        headers["Content-Type"] = "application/json"

    req = urllib.request.Request(f"{BASE_URL}{path}", data=data, headers=headers, method=method)
    try:
        with urllib.request.urlopen(req, timeout=5) as resp:
            raw = resp.read().decode("utf-8")
            ctype = resp.headers.get("Content-Type", "")
            if "application/json" in ctype:
                return resp.status, json.loads(raw)
            return resp.status, raw
    except urllib.error.HTTPError as err:
        raw = err.read().decode("utf-8")
        try:
            return err.code, json.loads(raw)
        except json.JSONDecodeError:
            return err.code, raw


def wait_for_server(timeout: float = 10.0) -> None:
    deadline = time.time() + timeout
    while time.time() < deadline:
        try:
            status, payload = http_req("GET", "/api/status")
            if status == 200 and isinstance(payload, dict) and payload.get("ok"):
                return
        except Exception:
            time.sleep(0.2)
    raise RuntimeError("Flask UI server did not start within timeout")


def main() -> None:
    if TEST_DATA_DIR.exists():
        shutil.rmtree(TEST_DATA_DIR)
    TEST_DATA_DIR.mkdir(parents=True, exist_ok=True)

    proc = subprocess.Popen(
        [sys.executable, str(UI_APP), "--data-dir", str(TEST_DATA_DIR), "--port", "5055"],
        cwd=str(REPO_ROOT),
        stdout=subprocess.PIPE,
        stderr=subprocess.PIPE,
        text=True,
    )

    try:
        wait_for_server()

        # 1. Static HTML/CSS/JS/logo/slogan assets load cleanly
        code, html = http_req("GET", "/")
        assert code == 200 and "Cella Central Hospital" in html and "Hospital Scheduler" in html
        assert "From every cell to feeling well." in html
        code, css = http_req("GET", "/static/styles.css")
        assert code == 200 and "--accent" in css
        code, js = http_req("GET", "/static/app.js")
        assert code == 200 and "refreshAll" in js
        with urllib.request.urlopen(f"{BASE_URL}/static/cella-logo.jpg", timeout=5) as logo_resp:
            assert logo_resp.status == 200 and len(logo_resp.read()) > 0
        with urllib.request.urlopen(f"{BASE_URL}/static/cella-slogan.png", timeout=5) as slogan_resp:
            assert slogan_resp.status == 200 and len(slogan_resp.read()) > 0

        # 2. Initial status
        code, res = http_req("GET", "/api/status")
        assert code == 200 and res["ok"] is True
        assert res["data"]["hasUndo"] is False

        # 3. Register patient & doctor
        code, res = http_req(
            "POST",
            "/api/patients",
            {
                "id": 101,
                "name": "Ahmed|Ali",
                "age": 30,
                "phone": "01012345678",
                "nationalID": "29501011234567",
                "bloodType": "O+",
                "allergies": "None",
            },
        )
        assert code == 200 and res["ok"] is True
        assert res["data"]["name"] == "Ahmed Ali"  # '|' sanitized safely

        code, res = http_req(
            "POST",
            "/api/doctors",
            {
                "id": 201,
                "name": "Dr. Karim",
                "specialty": "Cardiology",
                "isAvailable": True,
                "shiftStart": 900,
                "shiftEnd": 1700,
                "roomNumber": "C101",
            },
        )
        assert code == 200 and res["ok"] is True

        code, res = http_req("GET", "/api/patients")
        assert code == 200 and len(res["data"]) == 1
        code, res = http_req("GET", "/api/doctors")
        assert code == 200 and len(res["data"]) == 1

        # 4. Book appointment & reject double-booking
        code, res = http_req(
            "POST",
            "/api/appointments",
            {"patientId": 101, "doctorId": 201, "date": 20261215, "timeSlot": 930},
        )
        assert code == 200 and res["ok"] is True
        appt_id = res["data"]["appointmentId"]

        code, res = http_req(
            "POST",
            "/api/appointments",
            {"patientId": 101, "doctorId": 201, "date": 20261215, "timeSlot": 930},
        )
        assert code == 400 and res["ok"] is False and "Slot already booked" in res["error"]

        # 5. Suggest next slot
        code, res = http_req("GET", "/api/appointments/suggest?doctorId=201&date=20261215&desiredTime=930")
        assert code == 200 and res["data"]["suggestedSlot"] == 1000

        # 6. Cancel + Undo
        code, res = http_req("DELETE", f"/api/appointments/{appt_id}")
        assert code == 200 and res["ok"] is True
        code, res = http_req("GET", "/api/appointments")
        assert code == 200 and len(res["data"]) == 0

        code, res = http_req("POST", "/api/undo")
        assert code == 200 and res["ok"] is True
        code, res = http_req("GET", "/api/appointments")
        assert code == 200 and len(res["data"]) == 1

        # 7. Triage: walk-in + emergency preemption + invalid severity rejection
        code, res = http_req("POST", "/api/triage/walkin", {"patientId": 101})
        assert code == 200 and res["ok"] is True

        code, res = http_req(
            "POST",
            "/api/triage/emergency",
            {"patientId": 101, "severity": 9, "chiefComplaint": "Invalid"},
        )
        assert code == 400 and res["ok"] is False

        code, res = http_req(
            "POST",
            "/api/triage/emergency",
            {"patientId": 101, "severity": 1, "chiefComplaint": "Chest pain"},
        )
        assert code == 200 and res["ok"] is True

        code, res = http_req("POST", "/api/triage/call-next")
        assert code == 200 and res["data"]["source"] == "EMERGENCY" and res["data"]["severity"] == 1

        code, res = http_req("POST", "/api/triage/call-next")
        assert code == 200 and res["data"]["source"] == "WALKIN" and res["data"]["patientId"] == 101

        code, res = http_req("POST", "/api/triage/call-next")
        assert code == 400 and res["ok"] is False

        # 8. Verify CSV files were persisted in TEST_DATA_DIR via auto-save
        assert (TEST_DATA_DIR / "patients.csv").exists()
        assert (TEST_DATA_DIR / "doctors.csv").exists()
        assert (TEST_DATA_DIR / "appointments.csv").exists()

        print("All UI E2E tests passed!")
    finally:
        proc.terminate()
        try:
            proc.wait(timeout=5)
        except subprocess.TimeoutExpired:
            proc.kill()
            proc.wait(timeout=5)


if __name__ == "__main__":
    main()
