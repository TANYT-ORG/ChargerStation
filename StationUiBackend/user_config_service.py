from db.connection import getConnection
from user_group_service import normalize_email


USER_COLUMNS_CACHE = None


def split_display_name(display_name, fallback_email=None):
    cleaned_name = (display_name or "").strip()
    if cleaned_name:
        parts = cleaned_name.split(None, 1)
        first_name = parts[0]
        last_name = parts[1] if len(parts) > 1 else ""
        return first_name, last_name

    email_value = (fallback_email or "").strip()
    if email_value and "@" in email_value:
        return email_value.split("@", 1)[0], ""

    return "", ""


def get_user_columns(force_refresh=False):
    global USER_COLUMNS_CACHE

    if USER_COLUMNS_CACHE is not None and not force_refresh:
        return USER_COLUMNS_CACHE

    connection = getConnection()
    try:
        cursor = connection.cursor()
        cursor.execute("SHOW COLUMNS FROM User")
        USER_COLUMNS_CACHE = {row[0] for row in cursor.fetchall()}
        return USER_COLUMNS_CACHE
    finally:
        connection.close()


def build_display_name(user_row):
    display_name = str(user_row.get("display_name") or "").strip()
    if display_name:
        return display_name

    first_name = str(user_row.get("first_name") or "").strip()
    last_name = str(user_row.get("last_name") or "").strip()
    joined_name = " ".join(part for part in [first_name, last_name] if part).strip()
    if joined_name:
        return joined_name

    email = str(user_row.get("email") or "").strip()
    if email and "@" in email:
        return email.split("@", 1)[0]

    return email


def _configured_groups_by_email(config_users):
    groups_by_email = {}
    for user in config_users if isinstance(config_users, list) else []:
        email = str(user.get("email", "")).strip().lower()
        if not email:
            continue
        groups = []
        for group_id in user.get("groups", []):
            try:
                numeric_group_id = int(group_id)
            except (TypeError, ValueError):
                continue
            if numeric_group_id not in groups:
                groups.append(numeric_group_id)
        groups_by_email[email] = groups
    return groups_by_email


def get_dashboard_users(config_users=None, config_groups=None):
    connection = getConnection()
    columns = get_user_columns()
    groups_by_email = _configured_groups_by_email(config_users)

    try:
        cursor = connection.cursor(dictionary=True)
        cursor.execute("SELECT * FROM User ORDER BY email ASC")
        rows = cursor.fetchall()
    finally:
        connection.close()

    users = []
    for row in rows:
        email = normalize_email(row.get("email"))
        if not email:
            continue

        groups = list(groups_by_email.get(email, []))

        status = str(row.get("status") or "").strip() if "status" in columns else ""
        users.append(
            {
                "email": email,
                "display_name": build_display_name(row),
                "status": status or "Active",
                "groups": groups,
            }
        )

    return users


def update_dashboard_user(current_email, email, display_name, status):
    current_email = normalize_email(current_email)
    email = normalize_email(email)
    display_name = str(display_name or "").strip()
    status = str(status or "").strip()

    if not current_email:
        raise ValueError("current_email is required")
    if not email:
        raise ValueError("email is required")

    connection = getConnection()
    columns = get_user_columns()

    try:
        cursor = connection.cursor(dictionary=True)
        cursor.execute("SELECT * FROM User WHERE email = %s LIMIT 1", (current_email,))
        existing_user = cursor.fetchone()
        if existing_user is None:
            raise ValueError(f"User '{current_email}' was not found.")

        cursor.execute("SELECT user_id FROM User WHERE email = %s LIMIT 1", (email,))
        duplicate_user = cursor.fetchone()
        if duplicate_user and duplicate_user["user_id"] != existing_user["user_id"]:
            raise ValueError(f"User email '{email}' already exists.")

        updates = {}
        if "email" in columns:
            updates["email"] = email
        if "display_name" in columns:
            updates["display_name"] = display_name
        else:
            first_name, last_name = split_display_name(display_name, email)
            if "first_name" in columns:
                updates["first_name"] = first_name
            if "last_name" in columns:
                updates["last_name"] = last_name
        if "status" in columns:
            updates["status"] = status or "Active"

        if updates:
            assignments = ", ".join(f"{column} = %s" for column in updates.keys())
            values = list(updates.values()) + [existing_user["user_id"]]
            cursor.execute(f"UPDATE User SET {assignments} WHERE user_id = %s", values)
            connection.commit()
    finally:
        connection.close()
