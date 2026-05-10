from db.connection import getConnection

def search_library(search_type="none", value=None, start_year=None, end_year=None):
    conn = getConnection()
    cursor = conn.cursor(dictionary=True)

    params = []

    if search_type == "year":
        sql = """
              SELECT
                  s.songid,
                  s.title,
                  s.artist,
                  s.album,
                  s.year,
                  MIN(sf.duration) AS duration
              FROM Song s
                       JOIN SongFile sf ON s.songid = sf.songid
              WHERE s.year BETWEEN %s AND %s
              GROUP BY s.songid, s.title, s.artist, s.album, s.year
              ORDER BY s.artist, s.album, s.title \
              """
        params.extend([start_year, end_year])

    elif value:
        like_value = f"%{value}%"

        sql = """
              SELECT
                  songid,
                  title,
                  artist,
                  album,
                  year,
                  duration
              FROM (
                  SELECT
                  s.songid,
                  s.title,
                  s.artist,
                  s.album,
                  s.year,
                  MIN(sf.duration) AS duration,
                  MIN(
                  CASE
                  WHEN s.title LIKE %s THEN 1
                  WHEN s.artist LIKE %s THEN 2
                  WHEN s.album LIKE %s THEN 3
                  WHEN t.tagname LIKE %s THEN 4
                  ELSE 5
                  END
                  ) AS match_priority
                  FROM Song s
                  JOIN SongFile sf ON s.songid = sf.songid
                  LEFT JOIN TagEntry te ON s.songid = te.songid
                  LEFT JOIN Tags t ON te.tagid = t.tagid
                  WHERE
                  s.title LIKE %s
                  OR s.artist LIKE %s
                  OR s.album LIKE %s
                  OR t.tagname LIKE %s
                  GROUP BY s.songid, s.title, s.artist, s.album, s.year
                  ) ranked
              ORDER BY match_priority, artist, album, title \
              """

        params.extend([
            like_value, like_value, like_value, like_value,
            like_value, like_value, like_value, like_value
        ])

    else:
        sql = """
              SELECT
                  s.songid,
                  s.title,
                  s.artist,
                  s.album,
                  s.year,
                  MIN(sf.duration) AS duration
              FROM Song s
                       JOIN SongFile sf ON s.songid = sf.songid
              GROUP BY s.songid, s.title, s.artist, s.album, s.year
              ORDER BY s.artist, s.album, s.title \
              """

    cursor.execute(sql, params)
    rows = cursor.fetchall()

    cursor.close()
    conn.close()
    return rows
