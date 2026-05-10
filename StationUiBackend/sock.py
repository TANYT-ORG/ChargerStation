#!/usr/bin/env python
import asyncio
import base64
from websockets.asyncio.server import serve
from importer import import_song_mysql
from library import library_service as ls
import json
import os # for scanning folder 
import inspect
from datetime import datetime, timedelta, timezone
from dashboard_auth import consume_websocket_token
from user_config_service import get_dashboard_users, update_dashboard_user
from user_group_service import normalize_email

DEFAULT_ICECAST_URL = "https://wnhu-stream1.newhaven.edu:8051/stationengine"
SETTINGS_PATH = os.path.join(os.path.dirname(__file__), "db", "settings.json")
ANALYTICS_PATH = os.path.join(os.path.dirname(__file__), "db", "analytics.json")
PERMISSION_KEYS = (
	"can_access_dashboard",
	"can_manage_users",
	"can_manage_groups",
	"can_view_media_library",
	"can_upload_media_library",
	"can_delete_media_library",
	"can_edit_schedule",
	"can_view_analytics",
	"can_manage_system_settings",
)
DEFAULT_GROUPS = [
	{
		"name": "Administrators",
		"can_access_dashboard": True,
		"can_manage_users": True,
		"can_manage_groups": True,
		"can_view_media_library": True,
		"can_upload_media_library": True,
		"can_delete_media_library": True,
		"can_edit_schedule": True,
		"can_view_analytics": True,
		"can_manage_system_settings": True,
	},
	{
		"name": "Programming",
		"can_access_dashboard": True,
		"can_manage_users": False,
		"can_manage_groups": False,
		"can_view_media_library": True,
		"can_upload_media_library": False,
		"can_delete_media_library": False,
		"can_edit_schedule": True,
		"can_view_analytics": True,
		"can_manage_system_settings": False,
	},
	{
		"name": "Newsroom",
		"can_access_dashboard": True,
		"can_manage_users": False,
		"can_manage_groups": False,
		"can_view_media_library": True,
		"can_upload_media_library": True,
		"can_delete_media_library": False,
		"can_edit_schedule": True,
		"can_view_analytics": True,
		"can_manage_system_settings": False,
	},
	{
		"name": "Volunteers",
		"can_access_dashboard": True,
		"can_manage_users": False,
		"can_manage_groups": False,
		"can_view_media_library": False,
		"can_upload_media_library": False,
		"can_delete_media_library": False,
		"can_edit_schedule": False,
		"can_view_analytics": False,
		"can_manage_system_settings": False,
	},
]
def load_settings():
	if not os.path.exists(SETTINGS_PATH):
		return {}

	try:
		with open(SETTINGS_PATH, "r", encoding="utf-8") as handle:
			data = json.load(handle)
			return data if isinstance(data, dict) else {}
	except (OSError, json.JSONDecodeError):
		return {}


def save_settings(settings):
	os.makedirs(os.path.dirname(SETTINGS_PATH), exist_ok=True)
	with open(SETTINGS_PATH, "w", encoding="utf-8") as handle:
		json.dump(settings, handle, indent=2)


def load_analytics_data():
	if not os.path.exists(ANALYTICS_PATH):
		return {}

	try:
		with open(ANALYTICS_PATH, "r", encoding="utf-8") as handle:
			data = json.load(handle)
			return data if isinstance(data, dict) else {}
	except (OSError, json.JSONDecodeError):
		return {}


def analytics_message(unit):
	try:
		unit = int(unit)
	except (TypeError, ValueError):
		raise ValueError("unit must be an integer.")

	if unit < 0 or unit > 3:
		raise ValueError("unit must be between 0 and 3.")

	all_data = load_analytics_data()
	unit_data = all_data.get(str(unit))
	if not isinstance(unit_data, dict):
		raise ValueError(f"No analytics data available for unit {unit}.")

	return {
		"a": "analytics.refresh",
		"d": {
			"unit": unit,
			**unit_data,
		}
	}


def get_icecast_url():
	settings = load_settings()
	return settings.get("icecast_url", DEFAULT_ICECAST_URL)


def set_icecast_url(url):
	settings = load_settings()
	settings["icecast_url"] = url
	save_settings(settings)
	return url


def normalize_schedule_set_items(items):
	normalized = []
	for item in items if isinstance(items, list) else []:
		if isinstance(item, dict):
			title = str(item.get("title", "")).strip()
			drag_position = item.get("drag_position")
			drag_offset = item.get("drag_offset")
		else:
			title = str(item).strip()
			drag_position = None
			drag_offset = None

		if not title:
			continue

		normalized_item = {
			"title": title,
		}

		if isinstance(drag_position, dict):
			try:
				x = float(drag_position["x"])
				y = float(drag_position["y"])
				normalized_item["drag_position"] = {
					"x": x,
					"y": y,
				}
			except (KeyError, TypeError, ValueError):
				pass

		if isinstance(drag_offset, dict):
			try:
				x = float(drag_offset["x"])
				y = float(drag_offset["y"])
				normalized_item["drag_offset"] = {
					"x": x,
					"y": y,
				}
			except (KeyError, TypeError, ValueError):
				pass

		normalized.append(normalized_item)
	return normalized


def normalize_schedule_sets_by_block_id(raw_sets):
	normalized = {}
	if not isinstance(raw_sets, dict):
		return normalized

	for raw_block_id, raw_items in raw_sets.items():
		try:
			block_id = str(int(raw_block_id))
		except (TypeError, ValueError):
			continue
		normalized[block_id] = normalize_schedule_set_items(raw_items)

	return normalized


def get_schedule_sets_by_block_id():
	settings = load_settings()
	schedule_sets = normalize_schedule_sets_by_block_id(settings.get("schedule_sets_by_block_id", {}))
	settings["schedule_sets_by_block_id"] = schedule_sets
	save_settings(settings)
	return schedule_sets


def get_schedule_set_items(time_block_id):
	schedule_sets = get_schedule_sets_by_block_id()
	return list(schedule_sets.get(str(int(time_block_id)), []))


def set_schedule_set_items(time_block_id, items):
	settings = load_settings()
	schedule_sets = normalize_schedule_sets_by_block_id(settings.get("schedule_sets_by_block_id", {}))
	schedule_sets[str(int(time_block_id))] = normalize_schedule_set_items(items)
	settings["schedule_sets_by_block_id"] = schedule_sets
	save_settings(settings)
	return list(schedule_sets[str(int(time_block_id))])


def schedule_sets_message(time_block_id):
	block_id = int(time_block_id)
	if block_id <= 0:
		raise ValueError("time_block_id must be a positive integer.")

	return {
		"a": "schedule.sets",
		"d": {
			"time_block_id": block_id,
			"items": get_schedule_set_items(block_id),
		}
	}


def normalize_group_id(group_id):
	if isinstance(group_id, bool):
		return None
	try:
		value = int(group_id)
	except (TypeError, ValueError):
		return None
	return value if value > 0 else None


def next_group_id(groups):
	highest = 0
	for group in groups:
		group_id = normalize_group_id(group.get("id"))
		if group_id is not None:
			highest = max(highest, group_id)
	return highest + 1


def normalize_group(group, group_id):
	name = str(group.get("name", "")).strip() or "Unnamed Group"
	normalized = {
		"id": group_id,
		"name": name,
	}
	for key in PERMISSION_KEYS:
		normalized[key] = bool(group.get(key, False))
	return normalized


def normalize_user(user, group_ids, group_ids_by_name):
	email = normalize_email(user.get("email"))
	display_name = str(user.get("display_name", "")).strip()
	status = str(user.get("status", "")).strip()
	groups = []
	for group in user.get("groups", []):
		group_id = normalize_group_id(group)
		if group_id is None:
			group_key = str(group).strip()
			group_id = group_ids_by_name.get(group_key)
		if group_id is None:
			continue
		if group_id in group_ids and group_id not in groups:
			groups.append(group_id)

	return {
		"email": email,
		"display_name": display_name,
		"status": status,
		"groups": groups,
	}


def default_user_group_state():
	groups = []
	for raw_group in DEFAULT_GROUPS:
		groups.append(normalize_group(raw_group, next_group_id(groups)))
	return {"groups": groups, "users": []}


def normalize_user_group_state(state):
	if not isinstance(state, dict):
		state = {}

	raw_groups = state.get("groups", DEFAULT_GROUPS)
	raw_users = state.get("users", [])

	groups = []
	group_ids = set()
	group_names = set()
	group_ids_by_name = {}
	for raw_group in raw_groups:
		if not isinstance(raw_group, dict):
			continue
		group_id = normalize_group_id(raw_group.get("id"))
		if group_id is None or group_id in group_ids:
			group_id = next_group_id(groups)
		group = normalize_group(raw_group, group_id)
		group_ids.add(group["id"])
		if group["name"] in group_names:
			continue
		group_names.add(group["name"])
		group_ids_by_name[group["name"]] = group["id"]
		groups.append(group)

	users = []
	user_emails = set()
	for raw_user in raw_users:
		if not isinstance(raw_user, dict):
			continue
		user = normalize_user(raw_user, group_ids, group_ids_by_name)
		if not user["email"] or user["email"] in user_emails:
			continue
		user_emails.add(user["email"])
		users.append(user)

	return {
		"groups": groups,
		"users": users,
	}


def get_user_group_state():
	settings = load_settings()
	state = normalize_user_group_state(settings.get("user_group_state", default_user_group_state()))
	state["users"] = get_dashboard_users(state["users"], state["groups"])
	settings["user_group_state"] = {
		"groups": state["groups"],
		"users": state["users"],
	}
	save_settings(settings)
	return state


def save_user_group_state(state):
	settings = load_settings()
	normalized_state = normalize_user_group_state(state)
	normalized_state["users"] = get_dashboard_users(normalized_state["users"], normalized_state["groups"])
	settings["user_group_state"] = normalized_state
	save_settings(settings)
	return settings["user_group_state"]


def user_group_state_message():
	return {
		"a": "config.user_group_state",
		"d": get_user_group_state()
	}


def group_updated_message(group_id, group):
	return {
		"a": "config.group.updated",
		"d": {
			"group_id": group_id,
			"group": dict(group),
		}
	}


def broadcast_user_group_state():
	return broadcast(user_group_state_message())


def find_user(state, email):
	email = normalize_email(email)
	for user in state["users"]:
		if normalize_email(user["email"]) == email:
			return user
	return None


def find_group(state, group_id):
	for group in state["groups"]:
		if group["id"] == group_id:
			return group
	return None


def ensure_unique_user_email(state, email, current_email=None):
	email = normalize_email(email)
	current_email = normalize_email(current_email)
	for user in state["users"]:
		user_email = normalize_email(user["email"])
		if user_email == email and user_email != current_email:
			raise ValueError(f"User email '{email}' already exists.")


def ensure_unique_group_name(state, name, current_name=None):
	for group in state["groups"]:
		if group["name"] == name and group["name"] != current_name:
			raise ValueError(f"Group name '{name}' already exists.")


def next_group_name(state, base_name="New Group"):
	existing = {group["name"] for group in state["groups"]}
	if base_name not in existing:
		return base_name

	index = 2
	while True:
		candidate = f"{base_name} {index}"
		if candidate not in existing:
			return candidate
		index += 1


connected_websockets = set()


async def broadcast(message, exclude=None):
	dead = []
	for websocket in list(connected_websockets):
		if exclude is not None and websocket == exclude:
			continue
		try:
			await websocket.send(json.dumps(message))
		except Exception:
			dead.append(websocket)

	for websocket in dead:
		connected_websockets.discard(websocket)

# Custom decorator class for managing actions
class WSRouter:
	def __init__(self):
		self.actions = {}
	
	def action(self, name):
		def decorator(func):
			self.actions[name] = func
			return func
		return decorator
	
	async def handle(self, websocket):
		connected_websockets.add(websocket)
		try:
			async for message in websocket:
				try:
					print(f"Got message: '{message}'")
					data = json.loads(message)
					action = data.get("a")

					if action not in self.actions:
						await websocket.send('{"s":false,"r":"Unknown action!"}')
						continue

					handler = self.actions[action]

					# Build arguments dynamically
					payload = data.get("d") or {}
					args = self._build_args(handler, websocket, payload)

					response = await handler(**args)

					if response is None:
						continue

					if isinstance(response, str):
						response = {"d": {"m": response}}
					if isinstance(response, dict):
						response.setdefault("s", True)
					
					await websocket.send(json.dumps(response))
				except Exception as e:
					await websocket.send(json.dumps({
						"s": False,
						"d": {
							"r": str(e)
						}
					}))
					print(e)
		finally:
			connected_websockets.discard(websocket)
			close_uploads_for_socket(websocket)

	def _build_args(self, handler, websocket, data):
		sig = inspect.signature(handler)
		args = {}

		for name, param in sig.parameters.items():
			if name == "websocket":
				args[name] = websocket
				continue

			if name in data:
				args[name] = data[name]
			elif param.default != inspect._empty:
				args[name] = param.default
			else:
				raise ValueError(f"Missing required parameter: {name}")

		return args

# the main ws router instance
ws = WSRouter()

# Test action
@ws.action("test")
async def test(websocket):
	return {"d": {"msg": "Test action!"}}

# Ping action
@ws.action("ping")
async def ping(websocket):
	print("Ping!")
	return {"a": "pong"}


@ws.action("auth.user.get")
async def auth_user_get(websocket, token: str):
	user = consume_websocket_token(token)
	if user is None:
		raise ValueError("Invalid or expired websocket token.")

	return {
		"a": "auth.user",
		"d": {
			"name": user["name"],
			"email": user["email"],
		}
	}

from schedule_service import get_schedule_blocks

@ws.action("schedule.get")
async def schedule_get(websocket):
    return {
        "a": "schedule.blocks",
        "d": {
            "blocks": get_schedule_blocks()
        }
    }


@ws.action("schedule.sets.get")
async def schedule_sets_get(websocket, time_block_id: int):
	return schedule_sets_message(time_block_id)


@ws.action("schedule.sets.set")
async def schedule_sets_set(websocket, time_block_id: int, items: list):
	block_id = int(time_block_id)
	if block_id <= 0:
		raise ValueError("time_block_id must be a positive integer.")

	set_schedule_set_items(block_id, items)
	await broadcast(schedule_sets_message(block_id), exclude=websocket)
	return None


@ws.action("analytics.request")
async def analytics_request(websocket, unit: int):
	return analytics_message(unit)


def icecast_url_message():
	return {
		"a": "config.icecast_url",
		"d": {
			"url": get_icecast_url()
		}
	}


@ws.action("config.icecast_url.get")
async def icecast_url_get(websocket):
	return icecast_url_message()


@ws.action("config.icecast_url.set")
async def icecast_url_set(websocket, url: str):
	set_icecast_url(url)
	message = icecast_url_message()
	await broadcast(message)
	return None


@ws.action("config.user_group_state.get")
async def user_group_state_get(websocket):
	return user_group_state_message()


@ws.action("config.user.update")
async def user_update(websocket, current_email: str, email: str, display_name: str, status: str):
	state = get_user_group_state()
	user = find_user(state, current_email)
	if user is None:
		raise ValueError(f"User '{current_email}' was not found.")

	email = normalize_email(email)
	if not email:
		raise ValueError("User email cannot be empty.")

	ensure_unique_user_email(state, email, current_email)
	update_dashboard_user(current_email, email, display_name, status)
	user["email"] = email
	user["display_name"] = str(display_name).strip()
	user["status"] = str(status).strip()
	save_user_group_state(state)
	await broadcast_user_group_state()
	return None


@ws.action("config.user.group.assign")
async def user_group_assign(websocket, user_email: str, group_id: int):
	state = get_user_group_state()
	user = find_user(state, user_email)
	if user is None:
		raise ValueError(f"User '{user_email}' was not found.")
	group_id = normalize_group_id(group_id)
	if group_id is None:
		raise ValueError("group_id must be a positive integer.")
	if find_group(state, group_id) is None:
		raise ValueError(f"Group '{group_id}' was not found.")
	if group_id not in user["groups"]:
		user["groups"].append(group_id)
	save_user_group_state(state)
	await broadcast_user_group_state()
	return None


@ws.action("config.user.group.remove")
async def user_group_remove(websocket, user_email: str, group_id: int):
	state = get_user_group_state()
	user = find_user(state, user_email)
	if user is None:
		raise ValueError(f"User '{user_email}' was not found.")
	group_id = normalize_group_id(group_id)
	if group_id is None:
		raise ValueError("group_id must be a positive integer.")
	user["groups"] = [group for group in user["groups"] if group != group_id]
	save_user_group_state(state)
	await broadcast_user_group_state()
	return None


@ws.action("config.group.create")
async def group_create(websocket):
	state = get_user_group_state()
	group = normalize_group({"name": next_group_name(state)}, next_group_id(state["groups"]))
	state["groups"].append(group)
	save_user_group_state(state)
	await broadcast_user_group_state()
	return None


@ws.action("config.group.delete")
async def group_delete(websocket, group_id: int):
	state = get_user_group_state()
	group_id = normalize_group_id(group_id)
	if group_id is None:
		raise ValueError("group_id must be a positive integer.")
	group = find_group(state, group_id)
	if group is None:
		raise ValueError(f"Group '{group_id}' was not found.")

	state["groups"] = [item for item in state["groups"] if item["id"] != group_id]
	for user in state["users"]:
		user["groups"] = [user_group_id for user_group_id in user["groups"] if user_group_id != group_id]

	save_user_group_state(state)
	await broadcast_user_group_state()
	return None


@ws.action("config.group.update")
async def group_update(websocket, group_id: int, name: str, permissions: dict):
	state = get_user_group_state()
	group_id = normalize_group_id(group_id)
	if group_id is None:
		raise ValueError("group_id must be a positive integer.")
	group = find_group(state, group_id)
	if group is None:
		raise ValueError(f"Group '{group_id}' was not found.")

	name = str(name).strip()
	if not name:
		raise ValueError("Group name cannot be empty.")

	ensure_unique_group_name(state, name, group["name"])
	group["name"] = name
	for key in PERMISSION_KEYS:
		group[key] = bool(permissions.get(key, False))

	save_user_group_state(state)
	await broadcast(group_updated_message(group_id, group))
	await broadcast_user_group_state()
	return None

folder = "media/incoming"
active_uploads = {}


def _socket_uploads(websocket):
	return active_uploads.setdefault(id(websocket), {})


def close_uploads_for_socket(websocket):
	for upload in _socket_uploads(websocket).values():
		handle = upload.get("handle")
		if handle and not handle.closed:
			handle.close()
	active_uploads.pop(id(websocket), None)


def safe_upload_name(filename):
	name = os.path.basename(filename or "upload.bin")
	return name or "upload.bin"


def unique_upload_path(filename):
	os.makedirs(folder, exist_ok=True)
	base, ext = os.path.splitext(safe_upload_name(filename))
	path = os.path.join(folder, safe_upload_name(filename))
	counter = 1
	while os.path.exists(path):
		path = os.path.join(folder, f"{base}_{counter}{ext}")
		counter += 1
	return path

search_from_file = False
@ws.action("search.query")
async def search(websocket, query: str):
	if search_from_file:
		print("Searching for", folder)

		files = os.listdir(folder)
		sent_titles = set()

		for f in files:
			path = os.path.join(folder, f)

			if not os.path.isfile(path):
				continue

			name, _ = os.path.splitext(f)

			if query and query.lower() not in name.lower():
				continue

			key = name.lower()
			if key in sent_titles:
				continue
			sent_titles.add(key)

			song = {
				"title": name,
				"artist": ""
			}

			await websocket.send(json.dumps({
				"a": "search.result",
				"d": song
			}))
	else:
		print("Searching for", query)
		results = ls.search_library(value=query)

		sent_songids = set()

		for song in results:
			songid = song.get("songid")
			if songid in sent_songids:
				continue
			sent_songids.add(songid)

			await websocket.send(json.dumps({
				"a": "search.result",
				"d": song
			}))

	return {"a": "search.complete"}


@ws.action("upload.start")
async def upload_start(websocket, upload_id: str, filename: str, mime_type: str = "", total_bytes: int = 0, total_chunks: int = 0):
	uploads = _socket_uploads(websocket)
	if upload_id in uploads:
		old = uploads.pop(upload_id)
		if old.get("handle") and not old["handle"].closed:
			old["handle"].close()

	path = unique_upload_path(filename)
	handle = open(path, "wb")
	uploads[upload_id] = {
		"handle": handle,
		"path": path,
		"filename": safe_upload_name(filename),
		"mime_type": mime_type,
		"total_bytes": int(total_bytes),
		"total_chunks": int(total_chunks),
		"received_bytes": 0,
		"next_index": 0,
	}

	return {
		"a": "upload.started",
		"d": {
			"upload_id": upload_id,
			"filename": uploads[upload_id]["filename"],
			"total_bytes": int(total_bytes),
			"total_chunks": int(total_chunks),
		},
	}


@ws.action("upload.chunk")
async def upload_chunk(websocket, upload_id: str, index: int, total_chunks: int, chunk_b64: str):
	uploads = _socket_uploads(websocket)
	if upload_id not in uploads:
		return {
			"a": "upload.failed",
			"s": False,
			"d": {
				"upload_id": upload_id,
				"message": "Upload session was not found.",
			},
		}

	upload = uploads[upload_id]
	if int(index) != upload["next_index"]:
		return {
			"a": "upload.failed",
			"s": False,
			"d": {
				"upload_id": upload_id,
				"message": f"Unexpected chunk index {index}; expected {upload['next_index']}.",
			},
		}

	chunk = base64.b64decode(chunk_b64)
	upload["handle"].write(chunk)
	upload["received_bytes"] += len(chunk)
	upload["next_index"] += 1
	upload["total_chunks"] = int(total_chunks)

	total_bytes = upload["total_bytes"]
	progress = 0.0
	if total_bytes > 0:
		progress = upload["received_bytes"] / total_bytes

	return {
		"a": "upload.chunk.ack",
		"d": {
			"upload_id": upload_id,
			"index": int(index),
			"received_bytes": upload["received_bytes"],
			"total_bytes": total_bytes,
			"progress": progress,
		},
	}


@ws.action("upload.finish")
async def upload_finish(websocket, upload_id: str):
	uploads = _socket_uploads(websocket)
	if upload_id not in uploads:
		return {
			"a": "upload.failed",
			"s": False,
			"d": {
				"upload_id": upload_id,
				"message": "Upload session was not found.",
			},
		}

	upload = uploads.pop(upload_id)
	upload["handle"].flush()
	upload["handle"].close()

	if upload["total_chunks"] and upload["next_index"] != upload["total_chunks"]:
		return {
			"a": "upload.failed",
			"s": False,
			"d": {
				"upload_id": upload_id,
				"message": f"Upload ended after {upload['next_index']} of {upload['total_chunks']} chunks.",
			},
			}

	import_song_mysql.importIncomingFiles()

	return {
		"a": "upload.complete",
		"d": {
			"upload_id": upload_id,
			"filename": upload["filename"],
			"path": upload["path"],
			"bytes_written": upload["received_bytes"],
			"imported": True,
		},
	}

async def sock(websocket):
	await ws.handle(websocket)

async def main():
	async with serve(sock, "localhost", 8765) as server:
		await server.serve_forever()

if __name__ == "__main__":
	asyncio.run(main())
