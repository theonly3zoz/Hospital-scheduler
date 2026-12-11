import argparse
import os
from pathlib import Path
from flask import Flask, jsonify, render_template, request
from bridge import SchedulerBridge

BASE_DIR = Path(__file__).resolve().parent
REPO_ROOT = BASE_DIR.parent
DEFAULT_EXE = REPO_ROOT / "build" / "scheduler.exe"
DEFAULT_DATA_DIR = REPO_ROOT / "data"


def create_app(exe_path: str | None = None, data_dir: str | None = None) -> Flask:
    app = Flask(
        __name__,
        template_folder=str(BASE_DIR / "templates"),
        static_folder=str(BASE_DIR / "static"),
    )

    resolved_exe = exe_path or os.environ.get("SCHEDULER_EXE") or str(DEFAULT_EXE)
    resolved_data = data_dir or os.environ.get("SCHEDULER_DATA_DIR") or str(DEFAULT_DATA_DIR)
    bridge = SchedulerBridge(resolved_exe, resolved_data)
    app.config["BRIDGE"] = bridge

    def respond(result: dict):
        status_code = 200 if result.get("ok") else 400
        return jsonify(result), status_code

    @app.get("/")
    def index():
        return render_template("index.html")

    @app.get("/api/status")
    def api_status():
        return respond(bridge.send("STATUS"))

    @app.post("/api/reload")
    def api_reload():
        return respond(bridge.send("LOAD"))

    @app.post("/api/save")
    def api_save():
        return respond(bridge.send("SAVE"))

    @app.post("/api/undo")
    def api_undo():
        return respond(bridge.send("UNDO", auto_save=True))

    @app.get("/api/patients")
    def api_list_patients():
        return respond(bridge.send("LIST_PATIENTS"))

    @app.post("/api/patients")
    def api_add_patient():
        body = request.get_json(silent=True) or {}
        return respond(
            bridge.send(
                "ADD_PATIENT",
                body.get("id", ""),
                body.get("name", ""),
                body.get("age", ""),
                body.get("phone", ""),
                body.get("nationalID", ""),
                body.get("bloodType", ""),
                body.get("allergies", ""),
                auto_save=True,
            )
        )

    @app.get("/api/doctors")
    def api_list_doctors():
        return respond(bridge.send("LIST_DOCTORS"))

    @app.post("/api/doctors")
    def api_add_doctor():
        body = request.get_json(silent=True) or {}
        is_avail = body.get("isAvailable", True)
        avail_flag = "1" if is_avail in (True, 1, "1", "true", "True") else "0"
        return respond(
            bridge.send(
                "ADD_DOCTOR",
                body.get("id", ""),
                body.get("name", ""),
                body.get("specialty", ""),
                avail_flag,
                body.get("shiftStart", ""),
                body.get("shiftEnd", ""),
                body.get("roomNumber", ""),
                auto_save=True,
            )
        )

    @app.get("/api/appointments")
    def api_list_appointments():
        res = bridge.send("LIST_APPOINTMENTS")
        if not res.get("ok"):
            return respond(res)

        doctor_filter = request.args.get("doctorId", "").strip()
        date_filter = request.args.get("date", "").strip()
        items = res.get("data", [])

        if doctor_filter:
            try:
                doc_id = int(doctor_filter)
                items = [a for a in items if a.get("doctorId") == doc_id]
            except ValueError:
                return jsonify({"ok": False, "error": "Invalid doctorId filter"}), 400

        if date_filter:
            try:
                date_val = int(date_filter)
                items = [a for a in items if a.get("date") == date_val]
            except ValueError:
                return jsonify({"ok": False, "error": "Invalid date filter"}), 400

        return jsonify({"ok": True, "data": items}), 200

    @app.post("/api/appointments")
    def api_book_appointment():
        body = request.get_json(silent=True) or {}
        return respond(
            bridge.send(
                "BOOK_APPOINTMENT",
                body.get("patientId", ""),
                body.get("doctorId", ""),
                body.get("date", ""),
                body.get("timeSlot", ""),
                auto_save=True,
            )
        )

    @app.delete("/api/appointments/<int:appt_id>")
    def api_cancel_appointment(appt_id: int):
        return respond(bridge.send("CANCEL_APPOINTMENT", appt_id, auto_save=True))

    @app.get("/api/appointments/suggest")
    def api_suggest_slot():
        doctor_id = request.args.get("doctorId", "")
        date_val = request.args.get("date", "")
        desired = request.args.get("desiredTime", "")
        return respond(bridge.send("SUGGEST_SLOT", doctor_id, date_val, desired))

    @app.post("/api/triage/walkin")
    def api_add_walkin():
        body = request.get_json(silent=True) or {}
        return respond(bridge.send("ADD_WALKIN", body.get("patientId", "")))

    @app.post("/api/triage/emergency")
    def api_add_emergency():
        body = request.get_json(silent=True) or {}
        return respond(
            bridge.send(
                "ADD_EMERGENCY",
                body.get("patientId", ""),
                body.get("severity", ""),
                body.get("chiefComplaint", ""),
            )
        )

    @app.post("/api/triage/call-next")
    def api_call_next():
        return respond(bridge.send("CALL_NEXT"))

    return app


def main() -> None:
    parser = argparse.ArgumentParser(description="Hospital Scheduler Web Dashboard")
    parser.add_argument("--data-dir", default=None, help="Directory for CSV persistence")
    parser.add_argument("--exe", default=None, help="Path to scheduler.exe")
    parser.add_argument("--host", default="127.0.0.1", help="Bind host")
    parser.add_argument("--port", type=int, default=5000, help="Bind port")
    args = parser.parse_args()

    app = create_app(exe_path=args.exe, data_dir=args.data_dir)
    app.run(host=args.host, port=args.port, debug=False, use_reloader=False)


if __name__ == "__main__":
    main()
