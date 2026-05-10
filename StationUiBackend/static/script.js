let currentSong = null;
let email = localStorage.getItem("email");
let playerInitialized = false;
let songIntervalStarted = false;
let lastNowPlaying = "";

const API_BASE_URL = "https://stationengine.citlab.org";
const apiUrl = (path) => `${API_BASE_URL}${path}`;
async function loadQueuePreview() {
 try {
   const response = await fetch("/api/up-next");
   const songs = await response.json();


   if (!Array.isArray(songs)) {
     console.error("Queue response was not an array:", songs);
     return;
   }


   if (songs[0]) {
     fetchSongData(songs[0], "queue1");
   }
   if (songs[1]) {
     fetchSongData(songs[1], "queue2");
   }
   if (songs[2]) {
     fetchSongData(songs[2], "queue3");
   }
 } catch (err) {
   console.error("Error loading queue preview:", err);
 }
}




function initPlayer() {
 const audio = document.getElementById("audioPlayer");
 const playIcon = document.getElementById("playIcon");


 console.log("initPlayer()", { audio, playIcon });


 if (!audio || !playIcon) return false;


 if (playIcon.dataset.bound === "true") {
   console.log("play button already bound");
   return true;
 }


 playIcon.dataset.bound = "true";


 playIcon.addEventListener("click", () => {
   console.log("play button clicked");


   if (audio.paused) {
     audio.play()
       .then(() => {
         console.log("audio started");
         playIcon.classList.remove("fa-play-circle");
         playIcon.classList.add("fa-pause-circle");
       })
       .catch(err => console.error("audio failed:", err));
   } else {
     audio.pause();
     console.log("audio paused");
     playIcon.classList.remove("fa-pause-circle");
     playIcon.classList.add("fa-play-circle");
   }
 });


 if (!songIntervalStarted) {
 setInterval(updateCurrentSong, 2000);
 setInterval(loadQueuePreview, 5000);
 songIntervalStarted = true;
 updateCurrentSong();
 loadQueuePreview();
 }


 return true;
}


document.addEventListener("DOMContentLoaded", () => {
 console.log("DOMContentLoaded");
 initPlayer();
});


window.addEventListener("load", () => {
 console.log("window load");
 initPlayer();
});


// Function to parse the Icecast data
async function parseIcecast() {
 try {
   const response = await fetch("/icecast");
   const data = await response.json();


   let source = null;


   // New Flask route shape: /icecast returns the stationengine source directly
   if (data.server_name || data.title || data.yp_currently_playing) {
     source = data;
   }


   // Old Icecast shape: /icecast returns the full icestats object
   else if (data.icestats && data.icestats.source) {
     let sources = data.icestats.source;


     if (!Array.isArray(sources)) {
       sources = [sources];
     }


     source = sources.find(src =>
       (src.listenurl && src.listenurl.includes("/stationengine")) ||
       src.server_name === "WNHU Station Engine"
     );
   }


   if (!source) {
     console.log("No stationengine source found:", data);
     return null;
   }


   const rawTitle = source.title || source.yp_currently_playing || "";


   if (!rawTitle) {
     return null;
   }


   let artist = "";
   let title = rawTitle;


   if (rawTitle.includes(" - ")) {
     const parts = rawTitle.split(" - ");
     artist = parts[0].trim();
     title = parts.slice(1).join(" - ").trim();
   }


   return {
     title: title,
     artist: artist
   };


 } catch (error) {
   console.error("Icecast parse error:", error);
   return null;
 }
}


async function updateCurrentSong() {
 const nowPlaying = await parseIcecast();


 if (!nowPlaying) {
   return;
 }


 const newNowPlaying = nowPlaying.artist + " - " + nowPlaying.title;


 if (newNowPlaying !== lastNowPlaying) {
   lastNowPlaying = newNowPlaying;
   fetchSongData({ title: nowPlaying.title, artist: nowPlaying.artist }, "current");
 }
}
// iTunes fetch
// iTunes fetch with fallback to Liquidsoap/Icecast metadata
async function fetchSongData(songData, target) {
 if (!songData) return;


 const title = songData.title;
 const artist = songData.artist;
 if (!title || !artist) return;


 // Keep the real metadata from Icecast / queue.
 let trackName = title;
 let artistName = artist;
 let artworkUrl = null;


 try {
   const query = `${artist} ${title}`;
   const url = `https://itunes.apple.com/search?term=${encodeURIComponent(query)}&media=music&limit=1`;


   const response = await fetch(url);
   const data = await response.json();


   if (data.results.length > 0) {
     const result = data.results[0];


     // Only use iTunes for artwork, NOT title/artist.
     if (result.artworkUrl100) {
       artworkUrl = result.artworkUrl100.replace("100x100", "300x300");
     }
   } else {
     console.log("No iTunes artwork result for:", title, artist);
   }
 } catch (err) {
   console.error("iTunes lookup failed:", err);
 }


 if (target === "current") {
   document.getElementById("track").textContent = trackName;
   document.getElementById("artist").textContent = artistName;


   if (artworkUrl) {
     document.getElementById("artwork").src = artworkUrl;
   }


   checkTrackScroll();
   checkArtistScroll();
   currentSong = { title: trackName, artist: artistName };
 }


 if (target === "queue1") {
   document.getElementById("queued-song-1").textContent = trackName;
   document.getElementById("queued-artist-1").textContent = artistName;


   if (artworkUrl) {
     document.getElementById("queued-cover-1").src = artworkUrl;
   }
 }


 if (target === "queue2") {
   document.getElementById("queued-song-2").textContent = trackName;
   document.getElementById("queued-artist-2").textContent = artistName;


   if (artworkUrl) {
     document.getElementById("queued-cover-2").src = artworkUrl;
   }
 }


 if (target === "queue3") {
   document.getElementById("queued-song-3").textContent = trackName;
   document.getElementById("queued-artist-3").textContent = artistName;


   if (artworkUrl) {
     document.getElementById("queued-cover-3").src = artworkUrl;
   }
 }
}


function openNav() {
 document.getElementById("sideNav").style.width = "20vw";
}


function closeNav() {
 document.getElementById("sideNav").style.width = "0vw";
}


function openQueue() {
 document.getElementById("queueNav").style.height = "75%";
 document.getElementById("queueNav").style.paddingTop = "1%";
}


function closeQueue() {
 document.getElementById("queueNav").style.height = "0";
 document.getElementById("queueNav").style.paddingTop = "0%";
}


// Start session as soon as page loads
window.addEventListener("load", () => {
 if (!localStorage.getItem("sessionId")) {
   startSession();
 }
});


// End session only on closing tab
window.addEventListener("pagehide", (event) => {
 if (!event.persisted) {
   endSession();
 }
});
// Set up MSAL
const msalConfig = {
 auth: {
   clientId: "dfbed61f-e736-4e3f-8d4a-6a31e1c959ef",
   authority: "https://login.microsoftonline.com/common",
   redirectUri: apiUrl("/login")
 },
 cache: {
   cacheLocation: "localStorage",
   storeAuthStateInCookie: true
 }
};


// Create MSAL Instance
const msalInstance = new msal.PublicClientApplication(msalConfig);


let isInitialized = false;


// Initialize MSAL function
async function initializeMsal() {
 try {
   await msalInstance.initialize();
   isInitialized = true;
   const response = await msalInstance.handleRedirectPromise();


   if (response) {
     const account = response.account;
     const userEmail = account.username;
     const userName = account.name || userEmail;
     localStorage.setItem("email", userEmail);
     localStorage.setItem("name", userName);
     email = userEmail;

     await fetch("/api/auth/browser-session", {
       method: "POST",
       credentials: "same-origin",
       headers: { "Content-Type": "application/json" },
       body: JSON.stringify({ email: userEmail, name: userName })
     });


     // Check if user is an admin
     const adminRes = await fetch("/checkAdmin", {
         method: "POST",
         headers: { "Content-Type": "application/json" },
         body: JSON.stringify({ email: userEmail })
     });


     const isAdmin = await adminRes.json();


     if (isAdmin.isAdmin) {
       window.location.href = "/static/dashboard/DashboardApp.html";
       console.log("Redirecting to admin dashboard:");
       return; 
     }


     // For regular website users
     fetch("/checkUser", {
       method: "POST",
       headers: { "Content-Type": "application/json" },
       body: JSON.stringify({ email: userEmail })
     })
       .then(res => res.text())
       .then(result => {
         window.location.href = "/show";
         if (result === "new") {
           window.location.href = "/profile-setup";
         } else if (result === "exists") {
           window.location.href = "/";
         }
       });
   } else {
     const currentAccounts = msalInstance.getAllAccounts();
     if (currentAccounts.length > 0) {
       msalInstance.setActiveAccount(currentAccounts[0]);
       console.log("Account already exists:", currentAccounts[0]);
     }
   }
 } catch (error) {
   console.error("error:", error);
 }
}
initializeMsal();


async function signIn() {
 if (!isInitialized) {
   await initializeMsal();
 }
 try {
   await msalInstance.loginRedirect({
     scopes: ["user.read"],
     prompt: "select_account"
   });
 } catch (error) {
   console.error("Login Error:", error);
 }
}


async function sendLikedSong() {
 if (!currentSong) return;


 const data = {
   title: currentSong.title,
   artist: currentSong.artist,
   email: email
 };


 await fetch("http://localhost:8000/likedSong", {
   method: "POST",
   headers: { "Content-Type": "application/json" },
   body: JSON.stringify(data)
 });


 console.log("Liked song sent: ", data);
}


async function sendDislikedSong() {
 if (!currentSong) return;


 const data = {
   title: currentSong.title,
   artist: currentSong.artist,
   email: email
 };


 await fetch("http://localhost:8000/dislikedSong", {
   method: "POST",
   headers: { "Content-Type": "application/json" },
   body: JSON.stringify(data)
 });


 console.log("Disliked song sent: ", data);
}


if (!localStorage.getItem("sessionId")) {
 localStorage.setItem("sessionId", crypto.randomUUID());
}


async function startSession() {
 console.log("Session started");
 if (!email) {
   console.log("No email found — cannot start session.");
   return;
 }


 const data = {
   started_at: new Date().toISOString(),
   email: email
 };


 const res = await fetch("http://localhost:8000/startSession", {
   method: "POST",
   headers: { "Content-Type": "application/json" },
   body: JSON.stringify(data)
 });


 const result = await res.json();
 localStorage.setItem("sessionId", result.session_id);
 console.log("Started session:", data);
}


async function endSession() {
 const sessionId = localStorage.getItem("sessionId");


 const data = {
   ended_at: new Date().toISOString(),
   session_id: sessionId
 };


 const blob = new Blob([JSON.stringify(data)], { type: "application/json" });
 navigator.sendBeacon("http://localhost:8000/endSession", blob);


 localStorage.removeItem("sessionId");
 console.log("Session ended: ", data);
}

async function loadSchedulePage() {
    const scheduleBody = document.getElementById("schedule-body");

    if (!scheduleBody) {
        return;
    }

    try {
        const response = await fetch("/api/schedule");

        if (!response.ok) {
            throw new Error("Could not load schedule");
        }

        const data = await response.json();
        const blocks = data.blocks || [];

        scheduleBody.innerHTML = "";

        if (blocks.length === 0) {
            scheduleBody.innerHTML = "<p>No schedule blocks available.</p>";
            return;
        }

        blocks.forEach(block => {
            const startDate = new Date(block.start_unix * 1000);

            const timeText = startDate.toLocaleTimeString([], {
                hour: "numeric",
                minute: "2-digit"
            });

            const row = document.createElement("div");
            row.className = "schedule-row";

            row.innerHTML = `
                <div class="time-stamp">${timeText}</div>
                <div class="event-slot">${block.title}</div>
            `;

            scheduleBody.appendChild(row);
        });

    } catch (error) {
        console.error("Schedule error:", error);
        scheduleBody.innerHTML = "<p>Schedule could not be loaded right now.</p>";
    }
}

document.addEventListener("DOMContentLoaded", loadSchedulePage);

document.addEventListener("DOMContentLoaded", initPlayer);


function checkTrackScroll() {
 const track = document.getElementById("track");


 if (!track) {
   return;
 }


 track.classList.remove("scrolling");


 void track.offsetWidth;


 if (track.scrollWidth > track.parentElement.clientWidth) {
   track.classList.add("scrolling");
 }
}


function checkArtistScroll() {
 const artist = document.getElementById("artist");


 if (!artist) {
   return;
 }


 artist.classList.remove("scrolling");


 void artist.offsetWidth;


 if (artist.scrollWidth > artist.parentElement.clientWidth) {
   artist.classList.add("scrolling");
 }
}

async function loadWebsiteSchedule() {
  const scheduleBody = document.getElementById("schedule-body");

  if (!scheduleBody) {
    return;
  }

  try {
    console.log("Calling /api/schedule");

    const response = await fetch("/api/schedule");

    if (!response.ok) {
      throw new Error("Schedule API failed");
    }

    const data = await response.json();
    console.log("Schedule data:", data);

    const blocks = data.blocks || [];

    scheduleBody.innerHTML = "";

    if (blocks.length === 0) {
      scheduleBody.innerHTML = "<p>No schedule blocks found.</p>";
      return;
    }

    blocks.forEach(block => {
      const startDate = new Date(block.start_unix * 1000);

      const timeText = startDate.toLocaleTimeString([], {
        hour: "numeric",
        minute: "2-digit"
      });

      const row = document.createElement("div");
      row.className = "schedule-row";

      row.innerHTML = `
        <div class="time-stamp">${timeText}</div>
        <div class="event-slot">${block.title}</div>
      `;

      scheduleBody.appendChild(row);
    });

  } catch (error) {
    console.error("Schedule load error:", error);
    scheduleBody.innerHTML = "<p>Schedule could not be loaded.</p>";
  }
}

document.addEventListener("DOMContentLoaded", loadWebsiteSchedule);
