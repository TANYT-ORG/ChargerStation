from datetime import datetime, timedelta, timezone


def get_schedule_blocks():
    now = datetime.now(timezone.utc).replace(minute=0, second=0, microsecond=0)

    return [
        {
            "id": 1001,
            "title": "Morning Show",
            "start_unix": int((now - timedelta(hours=2)).timestamp()),
            "duration_minutes": 90
        },
        {
            "id": 1002,
            "title": "News Break",
            "start_unix": int((now + timedelta(hours=1)).timestamp()),
            "duration_minutes": 30
        },
        {
            "id": 1003,
            "title": "Drive Time",
            "start_unix": int((now + timedelta(days=1, hours=5)).timestamp()),
            "duration_minutes": 120
        }
    ]