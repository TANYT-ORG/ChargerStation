import sys
import os
import socket
import re

from flask import Flask, render_template, jsonify, send_file, Response, stream_with_context, request, redirect, session
from library import library_service as ls
from flask_cors import CORS
from db.connection import getConnection
from queue_eng.queue_service import get_full_queue
from schedule_service import get_schedule_blocks
from dashboard_auth import create_websocket_token, delete_websocket_token, identity_from_easy_auth_header, normalize_user_identity
from user_group_service import user_has_permission
import mysql.connector
import msal
from datetime import datetime, timedelta
import requests

# Create Flask app
app = Flask(__name__)
app.secret_key = os.environ.get("FLASK_SECRET_KEY", os.environ.get("SECRET_KEY", "stationengine-dev-secret"))
CORS(app)


# Database credentials
db = getConnection()


def get_liquidsoap_metadata():
   host = "127.0.0.1"
   port = 1234


   with socket.create_connection((host, port), timeout=10) as sock:
       sock.settimeout(2)


       sock.sendall(b"WNHU_Station_Engine.metadata\n")


       data = b""


       while True:
           try:
               chunk = sock.recv(4096)
           except socket.timeout:
               break


           if not chunk:
               break


           data += chunk


           if b"END" in data:
               break


   return data.decode("utf-8", errors="replace")


def parse_liquidsoap_metadata(raw_text):
   songs = []


   blocks = re.split(r"---\s*\d+\s*---", raw_text)


   for block in blocks:
       title_match = re.search(r'title="([^"]*)"', block)
       artist_match = re.search(r'artist="([^"]*)"', block)
       album_match = re.search(r'album="([^"]*)"', block)


       if title_match or artist_match:
           song = {
               "title": title_match.group(1) if title_match else "Unknown Title",
               "artist": artist_match.group(1) if artist_match else "Unknown Artist",
               "album": album_match.group(1) if album_match else ""
           }


           if song not in songs:
               songs.append(song)


   return songs


def is_partial_request():
   return request.headers.get("X-Requested-With") == "XMLHttpRequest"


def display_name_for_email(email, fallback_name=None):
   email = str(email or "").strip().lower()
   if not email:
      return str(fallback_name or "").strip()

   try:
      cursor = db.cursor(dictionary=True)
      cursor.execute("SELECT * FROM User WHERE email = %s LIMIT 1", (email,))
      user = cursor.fetchone()
   except Exception:
      user = None

   if user:
      display_name = str(user.get("display_name") or "").strip()
      if display_name:
         return display_name

      first_name = str(user.get("first_name") or "").strip()
      last_name = str(user.get("last_name") or "").strip()
      joined_name = " ".join(part for part in [first_name, last_name] if part).strip()
      if joined_name:
         return joined_name

   return str(fallback_name or "").strip() or email.split("@", 1)[0]


def current_dashboard_identity():
   session_user = session.get("dashboard_user")
   if isinstance(session_user, dict):
      user = normalize_user_identity(session_user.get("email"), session_user.get("name"))
      if user:
         user["name"] = display_name_for_email(user["email"], user["name"])
         return user

   user = identity_from_easy_auth_header(request.headers.get("X-MS-CLIENT-PRINCIPAL"))
   if user:
      user["name"] = display_name_for_email(user["email"], user["name"])
      return user

   for email_header, name_header in [
      ("X-MS-CLIENT-PRINCIPAL-NAME", "X-MS-CLIENT-PRINCIPAL-NAME"),
      ("X-Forwarded-Email", "X-Forwarded-User"),
      ("X-Auth-Request-Email", "X-Auth-Request-User"),
      ("X-Station-User-Email", "X-Station-User-Name"),
   ]:
      user = normalize_user_identity(
         request.headers.get(email_header),
         request.headers.get(name_header),
      )
      if user:
         user["name"] = display_name_for_email(user["email"], user["name"])
         return user

   return None


@app.route("/api/auth/browser-session", methods=["POST"])
def browser_session():
   data = request.get_json(silent=True) or {}
   user = normalize_user_identity(data.get("email"), data.get("name"))
   if not user:
      return jsonify({"error": "A valid email is required."}), 401

   user["name"] = display_name_for_email(user["email"], user["name"])
   session["dashboard_user"] = user
   return jsonify({"email": user["email"], "name": user["name"]})


@app.route("/api/dashboard/websocket-token")
def dashboard_websocket_token():
   user = current_dashboard_identity()
   if not user:
      return jsonify({"error": "No authenticated dashboard user was found."}), 401

   token = create_websocket_token(user)
   return jsonify({"websocket_token": token})


@app.route("/logout")
def dashboard_logout():
   delete_websocket_token(request.args.get("wst"))
   session.clear()
   return redirect("/")




@app.route("/")
def home():
   if is_partial_request():
       return render_template("partials/home.html")
   return render_template("layout.html", initial_content="partials/home.html", page_title="Home | WNHU")

@app.route("/api/schedule")
def api_schedule():
    return jsonify({
        "blocks": get_schedule_blocks()
    })
   
@app.route("/schedule")
def schedule():
   if is_partial_request():
       return render_template("partials/schedule.html")
   return render_template("layout.html", initial_content="partials/schedule.html", page_title="Schedule | WNHU")




@app.route("/show")
def show():
   if is_partial_request():
       return render_template("partials/show.html")
   return render_template("layout.html", initial_content="partials/show.html", page_title="Show | WNHU")




@app.route("/contact")
def contact():
   if is_partial_request():
       return render_template("partials/contact.html")
   return render_template("layout.html", initial_content="partials/contact.html", page_title="Contact Us | WNHU")




# @app.route("/player")
# def player():
#     return render_template("player.html")


@app.route("/player-fragment")
def player_fragment():
   return render_template("player-fragment.html")


@app.route("/media-player")
def media_player():
   return render_template("media-player.html")


@app.route("/profile-setup")
def profile_setup():
   return render_template("profile-setup.html")


@app.route("/login")
def login():
   return render_template("login.html")


# simple file-based audio streaming endpoint
@app.route("/stream/<path:filename>")
def stream_audio(filename):
   # Flasks static folder is used here; adjust path if files live elsewhere
   file_path = os.path.join(app.static_folder, filename)
   if not os.path.isfile(file_path):
       return "Not found", 404
   return send_file(file_path, mimetype="audio/mpeg")


# streaming by song id using your library service
@app.route("/stream/id/<int:song_id>")
def stream_by_id(song_id):
   song = ls.get_song(song_id)  # implement this in library_service if needed
   if not song or not song.get("file_path"):
       return "Not found", 404
   return send_file(song["file_path"], mimetype="audio/mpeg")


@app.route("/api/media/songs")
def list_songs():
   songs_arr = ls.search_library()
   songs = dict()
   songs["songs"] = songs_arr
   return jsonify(songs)


# Route for Checking if User Exists 
@app.route("/checkUser", methods=["POST"])
def check_user():


   email = request.json.get("email")


   # Read through emails on Database
   cursor = db.cursor(dictionary=True)
   cursor.execute("SELECT * FROM User WHERE email = %s", (email,))


   # Fetches one user (later think about if admins have two accounts for app and station engine)
   result = cursor.fetchone()


   if result:
       return "exists"
   else:
       return "new"
  
# Route for Creating a User on Mobile
@app.route("/createUserMobile", methods=["POST"])
def create_mobile_user ():


   # Data from profile setup page


   print("RAW DATA:", request.data)
   print("JSON PARSED:", request.json)


   data = request.get_json()


   first = data["first"]
   last = data["last"]
   email = data["email"]
   age = data["age"]
   gender = data["gender"]
   isUNHStudent = data["isUNHStudent"]
   mobile_or_web = data.get("mobile_or_web")
   dateCreated = data["dateCreated"]
   isAdmin = data.get("is_admin")


   # Insert into Users Table
   cursor = db.cursor()
   cursor.execute(""" INSERT INTO User (email, first_name, last_name, date_created, is_admin) VALUES (%s, %s, %s, %s, %s) """, (email, first, last, dateCreated, isAdmin))


   # Insert into User Metadata Table
   user_id = cursor.lastrowid
   cursor.execute(""" INSERT INTO UserMetaData (user_id, is_UNH_student, age, gender, mobile_or_web) VALUES (%s, %s, %s, %s, %s) """, (user_id, isUNHStudent, age, gender, mobile_or_web))


   db.commit()
   return "created"


# Route for Creating a User on Website
@app.route("/createUser", methods=["POST"])
def create_user ():


   data = request.form
   # Data from profile setup page


   first = data.get("first")
   last = data.get("last")
   email = request.form.get("email")
   age = data.get("age")
   gender = data.get("gender")
   isUNHStudent = 1 if data.get("isUNHStudent") == "on" else 0
   mobile_or_web = data.get("mobile_or_web")
   dateCreated = data.get("dateCreated")
   isAdmin = data.get("is_admin")


   # Insert into Users Table
   cursor = db.cursor()
   cursor.execute(""" INSERT INTO User (email, first_name, last_name, date_created, is_admin) VALUES (%s, %s, %s, %s, %s) """, (email, first, last, dateCreated, isAdmin))


   # Insert into User Metadata Table
   user_id = cursor.lastrowid
   cursor.execute(""" INSERT INTO UserMetaData (user_id, is_UNH_student, age, gender, mobile_or_web) VALUES (%s, %s, %s, %s, %s) """, (user_id, isUNHStudent, age, gender, mobile_or_web))


   db.commit()
   return "created"


# Route for logging out
@app.route("/mobileLogout", methods=["POST"])
def logout ():


   return {"success": True, "message": "Logged out"}, 200


# Route for liked songs
@app.route("/likedSong", methods=["POST"])
def likedSongs():


   data = request.get_json()


   songName = data["title"]
   artistName = data["artist"]
   email = data["email"]


   cursor = db.cursor(dictionary=True)


   # Get User_ID
   cursor.execute("""
   SELECT user_id FROM User WHERE email = %s LIMIT 1
   """, (email,))
   user = cursor.fetchone()


   # If no user, is not signed in, still store likes under user 28
   user_id = user["user_id"] if user else 28


   # Get Song_ID
   cursor.execute("""
       SELECT songid FROM Song WHERE title = %s AND artist = %s LIMIT 1
   """, (songName, artistName))
   song = cursor.fetchone()
   
   # Add check - if there is no song, insert song into database
   if not song:
       cursor.execute("""
       INSERT INTO Song (title, artist)
       VALUES (%s, %s)
       """, (songName, artistName))
       db.commit()


       song_id = cursor.lastrowid


   else:
       song_id = song["songid"]


   # Check that this is not already in the disliked songs
   cursor.execute("""
   DELETE FROM UserDislikedSongs
   WHERE user_id = %s AND songid = %s
   """, (user_id, song_id))


   # Insert into liked
   cursor.execute("""
   INSERT INTO UserLikedSongs (user_id, songid, liked_at)
   VALUES (%s, %s, NOW())
   """, (user_id, song_id))


   db.commit()
   return {"status": "liked"}


# Route for pulling user liked songs from database
@app.route("/pullLikedSongs", methods=["POST"])
def pullLikedSongs():
   data = request.get_json()
   email = data["email"]


   cursor = db.cursor(dictionary=True)


   cursor.execute("""
       SELECT user_id FROM User WHERE email = %s LIMIT 1
   """, (email,))
   user = cursor.fetchone()


   if not user:
       return {"songs": []}


   cursor.execute("""
       SELECT s.title, s.artist
       FROM UserLikedSongs uls
       JOIN Song s ON s.songid = uls.songid
       WHERE uls.user_id = %s
       ORDER BY uls.liked_at DESC
   """, (user["user_id"],))


   songs = cursor.fetchall()
   return {"songs": songs}


# Route for disliked songs
@app.route("/dislikedSong", methods=["POST"])
def dislikedSongs():


   data = request.get_json()


   songName = data["title"]
   artistName = data["artist"]
   email = data["email"]


   cursor = db.cursor(dictionary=True)


   # Get User_ID
   cursor.execute("""
   SELECT user_id FROM User WHERE email = %s LIMIT 1
   """, (email,))
   user = cursor.fetchone()


   # If no user, is not signed in, still store likes under user 28
   user_id = user["user_id"] if user else 28


   # Get Song_ID
   cursor.execute("""
       SELECT songid FROM Song WHERE title = %s AND artist = %s LIMIT 1
   """, (songName, artistName))
   song = cursor.fetchone()


       # Add check - if there is no song, insert song into database
   if not song:
       cursor.execute("""
       INSERT INTO Song (title, artist)
       VALUES (%s, %s)
       """, (songName, artistName))
       db.commit()


       song_id = cursor.lastrowid


   else:
       song_id = song["songid"]




   # Check that this is not already in the liked songs
   cursor.execute("""
   DELETE FROM UserLikedSongs
   WHERE user_id = %s AND songid = %s
   """, (user_id, song_id))


   # Insert into disliked
   cursor.execute("""
   INSERT INTO UserDislikedSongs (user_id, songid, disliked_at)
   VALUES (%s, %s, NOW())
   """, (user_id, song_id))


   db.commit()
   return {"status": "disliked"}


# route for getting next three songs from Liquidsoap metadata
LIQUIDSOAP_HOST = "127.0.0.1"
LIQUIDSOAP_PORT = 1234




def liquidsoap_command(command, timeout=5):
   with socket.create_connection((LIQUIDSOAP_HOST, LIQUIDSOAP_PORT), timeout=timeout) as sock:
       sock.settimeout(timeout)


       # Send command
       sock.sendall((command + "\n").encode("utf-8"))


       data = b""


       while True:
           chunk = sock.recv(4096)
           if not chunk:
               break


           data += chunk


           if b"\nEND" in data or data.endswith(b"END\n"):
               break


       text = data.decode("utf-8", errors="replace")
       return text




def parse_liquidsoap_metadata(raw):
   song = {}


   for line in raw.splitlines():
       line = line.strip()


       if "=" not in line:
           continue


       key, value = line.split("=", 1)
       key = key.strip()
       value = value.strip().strip('"')


       song[key] = value


   return song


@app.route("/api/up-next")
def api_up_next():
   try:
       # Get current request ID
       on_air_raw = liquidsoap_command("request.on_air")
       on_air_ids = re.findall(r"\b\d+\b", on_air_raw)
       current_id = on_air_ids[0] if on_air_ids else None


       # Get full Liquidsoap queue
       queue_raw = liquidsoap_command("radio_queue.queue")
       queue_ids = re.findall(r"\b\d+\b", queue_raw)


       songs = []


       for request_id in queue_ids:
           # Skip the current song if it appears in the queue
           if current_id and request_id == current_id:
               continue


           meta_raw = liquidsoap_command(f"request.metadata {request_id}")
           meta = parse_liquidsoap_metadata(meta_raw)


           title = meta.get("title", "").strip()
           artist = meta.get("artist", "").strip() or meta.get("album_artist", "").strip()
           album = meta.get("album", "").strip()


           if not title:
               continue


           song = {
               "request_id": request_id,
               "title": title,
               "artist": artist,
               "album": album
           }


           songs.append(song)


           if len(songs) == 3:
               break


       print("UP NEXT FROM LIQUIDSOAP:", songs)
       return jsonify(songs)


   except Exception as e:
       print("Liquidsoap up-next lookup failed:", e)
       return jsonify([])
  
@app.before_request
def refresh_session_timer():
   session_id = session.get('active_session_id')
  
   if session_id:
       cursor = db.cursor()
       cursor.execute("SELECT last_activity FROM SessionsData WHERE session_id = %s", (session_id,))
       res = cursor.fetchone()
      
       if res:
           last_active = res[0]
           if datetime.now() - last_active > timedelta(minutes=30):
               cursor.execute("UPDATE SessionsData SET ended_at = %s WHERE session_id = %s", (datetime.now(), session_id))
               session.pop('active_session_id', None) # Clear from browser
           else:
               cursor.execute("UPDATE SessionsData SET last_activity = %s WHERE session_id = %s", (datetime.now(), session_id))
       db.commit()


# Route for pulling all songs into Station Engine Dashboard
@app.route("/pullSongs", methods=["POST"])
def pullSongs():


   data = request.get_json() 


   cursor = db.cursor(dictionary=True)
   cursor.execute("SELECT * FROM Song")


   songs = cursor.fetchall()


   return jsonify({"songs": songs})
   
# gets icecast metadata for current song (:
@app.route("/icecast")
def icecast_proxy():
   url = "https://wnhu-stream1.newhaven.edu:8051/status-json.xsl"


   try:
       r = requests.get(url, timeout=5)
       data = r.json()


       sources = data.get("icestats", {}).get("source", [])


       if isinstance(sources, dict):
           sources = [sources]


       stationengine = None


       for source in sources:
           listenurl = source.get("listenurl", "")
           server_name = source.get("server_name", "")


           if "/stationengine" in listenurl or server_name == "WNHU Station Engine":
               stationengine = source
               break


       if not stationengine:
           return jsonify({
               "error": "stationengine mount not found",
               "sources": sources
           }), 404


       return jsonify(stationengine)


   except Exception as e:
       return jsonify({"error": str(e)}), 500


# Check if user can access the dashboard.
@app.route("/checkAdmin", methods=["POST"])
def checkAdmin():
   data = request.get_json()


   email = data["email"] # use email to check admin

   if user_has_permission(email, "can_access_dashboard"):
       return {"isAdmin": True}

   cursor = db.cursor(dictionary=True)


   cursor.execute("""
       SELECT is_admin FROM User WHERE email = %s LIMIT 1
   """, (email,)
   )
   user = cursor.fetchone()


   # will give 0 if not admin, 1 if admin
   if not user:
       return {"isAdmin": False}


   return {"isAdmin": bool(user["is_admin"])}


# add checks for admin on loading station engine citlab


if __name__ == "__main__":
   app.run(host="localhost", port=8000, debug=False)




