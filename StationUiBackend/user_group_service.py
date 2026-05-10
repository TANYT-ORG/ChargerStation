import json
import os


SETTINGS_PATH = os.path.join(os.path.dirname(__file__), "db", "settings.json")


def normalize_email(email):
    return str(email or "").strip().lower()


def load_settings():
    if not os.path.exists(SETTINGS_PATH):
        return {}

    try:
        with open(SETTINGS_PATH, "r", encoding="utf-8") as handle:
            data = json.load(handle)
            return data if isinstance(data, dict) else {}
    except (OSError, json.JSONDecodeError):
        return {}


def get_user_group_state():
    settings = load_settings()
    state = settings.get("user_group_state", {})
    return state if isinstance(state, dict) else {}


def _group_ids_by_name(state):
    groups = state.get("groups", [])
    group_ids = {}

    for group in groups if isinstance(groups, list) else []:
        if not isinstance(group, dict):
            continue

        name = str(group.get("name", "")).strip().lower()
        if not name:
            continue

        try:
            group_id = int(group.get("id"))
        except (TypeError, ValueError):
            continue

        group_ids.setdefault(name, set()).add(group_id)

    return group_ids


def _groups_by_id(state):
    groups = state.get("groups", [])
    group_lookup = {}

    for group in groups if isinstance(groups, list) else []:
        if not isinstance(group, dict):
            continue

        try:
            group_id = int(group.get("id"))
        except (TypeError, ValueError):
            continue

        group_lookup[group_id] = group

    return group_lookup


def get_user_groups(email, state=None):
    normalized_email = normalize_email(email)
    if not normalized_email:
        return []

    state = state or get_user_group_state()
    users = state.get("users", [])

    for user in users if isinstance(users, list) else []:
        if normalize_email(user.get("email")) != normalized_email:
            continue

        groups = []
        for group_id in user.get("groups", []):
            try:
                numeric_group_id = int(group_id)
            except (TypeError, ValueError):
                continue
            if numeric_group_id not in groups:
                groups.append(numeric_group_id)
        return groups

    return []


def user_is_in_group(email, group_name, state=None):
    state = state or get_user_group_state()
    target_name = str(group_name or "").strip().lower()
    if not target_name:
        return False

    valid_group_ids = _group_ids_by_name(state).get(target_name, set())
    if not valid_group_ids:
        return False

    return any(group_id in valid_group_ids for group_id in get_user_groups(email, state))


def user_has_permission(email, permission_key, state=None):
    state = state or get_user_group_state()
    permission_key = str(permission_key or "").strip()
    if not permission_key:
        return False

    groups_by_id = _groups_by_id(state)
    for group_id in get_user_groups(email, state):
        group = groups_by_id.get(group_id)
        if group and bool(group.get(permission_key)):
            return True

    return False
