import base64
import json
import os
import secrets
from datetime import datetime, timedelta, timezone

TOKEN_TTL_SECONDS = 300
TOKEN_STORE_PATH = os.path.join(os.path.dirname(__file__), "db", "dashboard_ws_tokens.json")


def _now():
	return datetime.now(timezone.utc)


def _parse_datetime(value):
	try:
		return datetime.fromisoformat(value)
	except (TypeError, ValueError):
		return datetime.fromtimestamp(0, timezone.utc)


def _load_tokens():
	if not os.path.exists(TOKEN_STORE_PATH):
		return {}

	try:
		with open(TOKEN_STORE_PATH, "r", encoding="utf-8") as handle:
			data = json.load(handle)
			return data if isinstance(data, dict) else {}
	except (OSError, json.JSONDecodeError):
		return {}


def _save_tokens(tokens):
	os.makedirs(os.path.dirname(TOKEN_STORE_PATH), exist_ok=True)
	tmp_path = TOKEN_STORE_PATH + ".tmp"
	with open(tmp_path, "w", encoding="utf-8") as handle:
		json.dump(tokens, handle)
	os.replace(tmp_path, TOKEN_STORE_PATH)


def _prune_expired(tokens):
	now = _now()
	return {
		token: user
		for token, user in tokens.items()
		if _parse_datetime(user.get("expires_at")) > now
	}


def normalize_user_identity(email, name=None):
	email = str(email or "").strip().lower()
	name = str(name or "").strip()

	if not email or "@" not in email:
		return None

	if not name:
		name = email.split("@", 1)[0]

	return {
		"email": email,
		"name": name,
	}


def create_websocket_token(user):
	tokens = _prune_expired(_load_tokens())
	token = secrets.token_urlsafe(32)
	tokens[token] = {
		"email": user["email"],
		"name": user["name"],
		"expires_at": (_now() + timedelta(seconds=TOKEN_TTL_SECONDS)).isoformat(),
	}
	_save_tokens(tokens)
	return token


def consume_websocket_token(token):
	token = str(token or "").strip()
	if not token:
		return None

	tokens = _prune_expired(_load_tokens())
	user = tokens.pop(token, None)
	_save_tokens(tokens)

	if not user:
		return None

	return normalize_user_identity(user.get("email"), user.get("name"))


def delete_websocket_token(token):
	token = str(token or "").strip()
	if not token:
		return False

	tokens = _prune_expired(_load_tokens())
	deleted = token in tokens
	tokens.pop(token, None)
	_save_tokens(tokens)
	return deleted


def identity_from_easy_auth_header(encoded_principal):
	if not encoded_principal:
		return None

	try:
		padding = "=" * (-len(encoded_principal) % 4)
		decoded = base64.b64decode(encoded_principal + padding).decode("utf-8")
		principal = json.loads(decoded)
	except (ValueError, json.JSONDecodeError):
		return None

	claims = principal.get("claims", [])
	claims_by_type = {
		claim.get("typ"): claim.get("val")
		for claim in claims
		if isinstance(claim, dict)
	}

	email = (
		claims_by_type.get("preferred_username")
		or claims_by_type.get("email")
		or principal.get("userDetails")
	)
	name = claims_by_type.get("name") or principal.get("userDetails")
	return normalize_user_identity(email, name)
