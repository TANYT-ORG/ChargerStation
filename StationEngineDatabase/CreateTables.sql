USE radio_db;

-- Temporarily disable foreign key checks to avoid dependency issues
SET FOREIGN_KEY_CHECKS = 0;

CREATE TABLE IF NOT EXISTS Song (
    songid INT AUTO_INCREMENT PRIMARY KEY,
    title VARCHAR(255) NOT NULL,
    artist VARCHAR(255) NOT NULL,
    album VARCHAR(255),
    genre VARCHAR(100),
    year INT,
    tracknumber INT
);

CREATE TABLE IF NOT EXISTS SongFile (
    fileid INT AUTO_INCREMENT PRIMARY KEY,
    songid INT NOT NULL,
    duration INT NOT NULL, -- seconds
    channels INT,
    codec VARCHAR(50),
    filepath VARCHAR(500) NOT NULL,
    filehash VARCHAR(64) NOT NULL UNIQUE,
    FOREIGN KEY (songid) REFERENCES Song(songid) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS Tags (
    tagid INT AUTO_INCREMENT PRIMARY KEY,
    tagname VARCHAR(100) NOT NULL UNIQUE
);

CREATE TABLE IF NOT EXISTS TagEntry (
    songtagid INT AUTO_INCREMENT PRIMARY KEY,
    songid INT NOT NULL,
    tagid INT NOT NULL,
    UNIQUE (songid, tagid),
    FOREIGN KEY (songid) REFERENCES Song(songid) ON DELETE CASCADE,
    FOREIGN KEY (tagid) REFERENCES Tags(tagid) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS PlayHistory (
    playid INT AUTO_INCREMENT PRIMARY KEY,
    songid INT NOT NULL,
    played_at DATETIME NOT NULL,
    FOREIGN KEY (songid) REFERENCES Song(songid)
);

CREATE TABLE IF NOT EXISTS SongRating (
    songid INT PRIMARY KEY,
    likes INT DEFAULT 0,
    dislikes INT DEFAULT 0,
    FOREIGN KEY (songid) REFERENCES Song(songid)
);

CREATE TABLE IF NOT EXISTS Playlist (
    playlistid INT AUTO_INCREMENT PRIMARY KEY,
    showid INT NOT NULL,
    playlist_name VARCHAR(255) NOT NULL,
    max_duration INT NOT NULL,
    created_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    FOREIGN KEY (showid) REFERENCES Shows(showid) ON DELETE CASCADE
);

CREATE TABLE IF NOT EXISTS PlaylistEntry (
    entryid INT AUTO_INCREMENT PRIMARY KEY,
    playlistid INT NOT NULL,
    songid INT NOT NULL,
    position INT NOT NULL,
    FOREIGN KEY (playlistid) REFERENCES Playlist(playlistid) ON DELETE CASCADE,
    FOREIGN KEY (songid) REFERENCES Song(songid),
    UNIQUE (playlistid, position)
);

CREATE TABLE IF NOT EXISTS Shows (
    showid INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(255) NOT NULL UNIQUE,

    start_time TIME NOT NULL,
    end_time TIME NOT NULL,

    frequency ENUM('weekly', 'biweekly', 'monthly', 'one_time') NOT NULL,

    day_of_week ENUM(
        'monday','tuesday','wednesday',
        'thursday','friday','saturday','sunday'
    ) NULL,

    specific_date DATE NULL,

    repeat_until DATE NULL,

    is_indefinite BOOLEAN DEFAULT FALSE,

    CHECK (start_time < end_time),

    CHECK (
        (frequency = 'one_time' AND specific_date IS NOT NULL)
        OR
        (frequency != 'one_time')
    )
);

CREATE TABLE IF NOT EXISTS StationMedia (
    mediaid INT AUTO_INCREMENT PRIMARY KEY,
    name VARCHAR(255),
    filepath VARCHAR(500) NOT NULL,
    duration INT NOT NULL,
    media_type ENUM(
        'LEGAL_ID',
        'SWEEPER',
        'PROMO',
        'NEW_SWEEPER'
    ) NOT NULL
);

-- Queue Tables

CREATE TABLE IF NOT EXISTS PlaybackQueue (
    queueid INT AUTO_INCREMENT PRIMARY KEY,
    play_time DATETIME NOT NULL,
    media_type ENUM('SONG','MEDIA') NOT NULL,
    songid INT NULL,
    mediaid INT NULL,
    source ENUM('AUTO','PLAYLIST','SHOW','MANUAL') DEFAULT 'AUTO',
    showid INT NULL,
    notes VARCHAR(255),

    FOREIGN KEY (songid) REFERENCES Song(songid),
    FOREIGN KEY (mediaid) REFERENCES StationMedia(mediaid),
    FOREIGN KEY (showid) REFERENCES Shows(showid)
);

ALTER TABLE PlaybackQueue
ADD COLUMN dispatched_at DATETIME NULL,
ADD COLUMN played_at DATETIME NULL,
ADD COLUMN dispatch_status ENUM('PENDING','DISPATCHED','PLAYED','SKIPPED') DEFAULT 'PENDING',
ADD COLUMN filepath_snapshot VARCHAR(500) NULL;
CREATE INDEX idx_play_time ON PlaybackQueue(play_time);

CREATE TABLE IF NOT EXISTS GenreSchedule (
    scheduleid INT AUTO_INCREMENT PRIMARY KEY,
    genre VARCHAR(100),
    day_of_week ENUM(
        'Monday','Tuesday','Wednesday','Thursday',
        'Friday','Saturday','Sunday'
    ),
    start_time TIME,
    end_time TIME
);
ALTER TABLE Song
ADD COLUMN release_date DATE NULL;

ALTER TABLE PlaybackQueue
MODIFY play_time DATETIME(3) NOT NULL;
-- User Tables


CREATE TABLE IF NOT EXISTS User (
    user_id INT AUTO_INCREMENT PRIMARY KEY,
    email VARCHAR(255) NOT NULL UNIQUE,
    first_name VARCHAR(255) NOT NULL,
    last_name VARCHAR(255) NOT NULL,
    date_created VARCHAR(255) NOT NULL, 
    is_admin BOOLEAN NOT NULL
);

CREATE TABLE IF NOT EXISTS UserMetaData (
    user_id INT NOT NULL, 
    is_UNH_student BOOLEAN NOT NULL, 
    age int NOT NULL,
    gender VARCHAR(255) NOT NULL,
    FOREIGN KEY (user_id) REFERENCES User(user_id),
    mobile_or_web BOOLEAN -- false = mobile, true = web
);

CREATE TABLE IF NOT EXISTS UserLikedSongs (
    user_id INT NOT NULL,
    songid INT NOT NULL,
    liked_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, songid),
    FOREIGN KEY (user_id) REFERENCES User(user_id),
    FOREIGN KEY (songid) REFERENCES Song(songid)
);

CREATE TABLE IF NOT EXISTS UserDislikedSongs (
    user_id INT NOT NULL,
    songid INT NOT NULL, 
    disliked_at DATETIME DEFAULT CURRENT_TIMESTAMP,
    PRIMARY KEY (user_id, songid),
    FOREIGN KEY (user_id) REFERENCES User(user_id),
    FOREIGN KEY (songid) REFERENCES Song(songid)
);

-- Session Table

CREATE TABLE IF NOT EXISTS SessionsData (
    user_id INT NOT NULL,
    started_at DATETIME,
    ended_at DATETIME,
    -- add show id later? 
    FOREIGN KEY (user_id) REFERENCES User(user_id)
);

-- Re-enable foreign key checks

-- archive

CREATE TABLE IF NOT EXISTS PlaybackQueueArchive (
    queueid INT,
    play_time DATETIME NOT NULL,
    media_type ENUM('SONG','MEDIA') NOT NULL,
    songid INT NULL,
    mediaid INT NULL,
    source ENUM('AUTO','PLAYLIST','SHOW','MANUAL'),
    showid INT NULL,
    notes VARCHAR(255),

    archived_at DATETIME DEFAULT CURRENT_TIMESTAMP
);
SET FOREIGN_KEY_CHECKS = 1;
