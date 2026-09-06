# Station Engine

Station Engine is a full‑stack, multi‑platform broadcasting system developed as the Capstone Project for the University of New Haven in collaboration with **Bruce Barber**, General Manager of **WNHU 88.7 FM**.  
This repository contains **all components** of the system — backend, database, web interface, and both mobile applications.

The goal of Station Engine was to replace the station’s outdated workflow with a modern, unified platform that improves song management, automation, user permissions, and remote access for students and station administrators.

---

## 📡 Project Overview

WNHU’s existing software required hours to upload and EQ songs, lacked remote access, and offered limited control over the automation queue. After meeting with Bruce Barber and the radio team, we designed Station Engine to solve these problems through:

- A modern web dashboard  
- A custom backend + database  
- iOS and Android mobile apps  
- A unified authentication and user‑permission system  
- Tools for uploading, managing, and interacting with station content  

This repository contains **every part of the system**, organized into separate folders.

---

## 🧩 Repository Structure

```
ChargerStation/
├── StationEngineDatabase/      # MySQL database schema, migrations, and data models
├── StationUiBackend/           # Flask backend, REST API, authentication, permissions
├── station-ui/                 # Admin Dashboard and Web Frontend
├── wnhu-mobile-app-android/    # Native Android app (Kotlin)
├── wnhu-mobile-app-ios/        # Native iOS app (SwiftUI)
└── .DS_Store
```

---

## 🚀 Features

### Admin Dashboard
- Complete replacement for WNHU’s legacy automation workflow  
- Faster song upload + EQ pipeline  
- Remote access for admins and show hosts  
- Role‑based permissions for students, hosts, and administrators  
- Unified login system across web + mobile  

### Web Dashboard
- User analytics  
- Song queue management  
- Show scheduling  
- Admin tools for permissions and content control  

### Mobile Apps (iOS + Android)
- Listen to WNHU live  
- Like songs and interact with station content  
- User authentication  
- Cross‑platform UI parity  

### Backend + Database
- Flask REST API  
- MySQL database for users, songs, permissions, analytics  
- Secure authentication and user creation system  
- Shared endpoints used by web + mobile clients  

---

## 🛠️ Tech Stack

### Backend
- **Flask (Python)**  
- **MySQL**  
- **REST API architecture**

### Web Frontend
- **HTML / CSS / JavaScript**  
- Custom UI components  
- Admin dashboard

### Mobile Apps
- **iOS:** Swift + SwiftUI  
- **Android:** Kotlin  
- Shared authentication + user interaction features

### Admin Dashboard
- C / C++ components  
- Shell scripts  
- CMake  
- Python utilities

---

### Collaboration
We worked directly with **Bruce Barber**, General Manager of WNHU 88.7 FM, to understand the station’s workflow and build software that would be used beyond the Capstone EXPO.

---

## 🎓 Capstone Context

Station Engine was presented at the **Spring 2026 Engineering & Computer Science EXPO** and later contributed to your nomination and induction into the University of New Haven’s Spring 2026 recognition program.

This project represents:
- Real‑world software used by an actual radio station  
- A full multi‑platform system built by a 5‑person team  
- A complete redesign of WNHU’s digital workflow  
- A production‑ready solution that can be expanded in the future  

---
