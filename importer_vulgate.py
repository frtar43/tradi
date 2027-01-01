#!/usr/bin/env python3
"""
Script d'importation intégrale de la Vulgate latine dans tradi.db
Corrigé avec noms de livres officiels de la Vulgate.
"""

import sqlite3
import urllib.request
import json
import os
import sys

URL_VULGATE_JSON = "https://raw.githubusercontent.com/midvash/bible-data/main/versions/la/vulg/vulg.json"
DB_PATH = "tradi.db"

# Noms latins traditionnels des livres de la Vulgate
NOMS_LATINS = {
    "Gen": "Genesis", "Exod": "Exodus", "Lev": "Leviticus", "Num": "Numeri", "Deut": "Deuteronomium",
    "Josh": "Iosue", "Judg": "Iudices", "Ruth": "Ruth", "1Sam": "I Samuelis", "2Sam": "II Samuelis",
    "1Kgs": "I Regum", "2Kgs": "II Regum", "1Chr": "I Paralipomenon", "2Chr": "II Paralipomenon",
    "Ezra": "Esdrae", "Neh": "Nehemiae", "Esth": "Esther", "Job": "Iob", "Ps": "Psalmi",
    "Prov": "Proverbia", "Eccl": "Ecclesiastes", "Song": "Canticum Canticorum", "Isa": "Isaias",
    "Jer": "Ieremias", "Lam": "Lamentationes", "Ezek": "Ezechiel", "Dan": "Daniel",
    "Hos": "Osee", "Joel": "Ioel", "Amos": "Amos", "Obad": "Abdias", "Jonah": "Ionas",
    "Mic": "Michaeas", "Nah": "Nahum", "Hab": "Habacuc", "Zeph": "Sophonias", "Hag": "Aggaeus",
    "Zech": "Zacharias", "Mal": "Malachias",
    "Matt": "Evangelium secundum Matthaeum", "Mark": "Evangelium secundum Marcum",
    "Luke": "Evangelium secundum Lucam", "John": "Evangelium secundum Ioannem",
    "Acts": "Actus Apostolorum", "Rom": "Epistula ad Romanos",
    "1Cor": "I ad Corinthios", "2Cor": "II ad Corinthios", "Gal": "Epistula ad Galatas",
    "Eph": "Epistula ad Ephesios", "Phil": "Epistula ad Philippenses",
    "Col": "Epistula ad Colossenses", "1Thess": "I ad Thessalonicenses", "2Thess": "II ad Thessalonicenses",
    "1Tim": "I ad Timotheum", "2Tim": "II ad Timotheum", "Titus": "Epistula ad Titum",
    "Phlm": "Epistula ad Philemonem", "Heb": "Epistula ad Hebraeos", "Jas": "Epistula Iacobi",
    "1Pet": "I Petri", "2Pet": "II Petri", "1John": "I Ioannis", "2John": "II Ioannis",
    "3John": "III Ioannis", "Jude": "Epistula Iudae", "Rev": "Apocalypsis Ioannis"
}

def init_tables(conn):
    cursor = conn.cursor()
    cursor.execute("""
    CREATE TABLE IF NOT EXISTS bible_vulgate (
        id INTEGER PRIMARY KEY AUTOINCREMENT,
        livre TEXT NOT NULL,
        chapitre INTEGER NOT NULL,
        verset INTEGER NOT NULL,
        texte_latin TEXT NOT NULL
    );
    """)
    cursor.execute("CREATE INDEX IF NOT EXISTS idx_bible_ref ON bible_vulgate (livre, chapitre, verset);")
    cursor.execute("CREATE INDEX IF NOT EXISTS idx_bible_livre ON bible_vulgate (livre);")
    conn.commit()

def telecharger_et_inserer(conn):
    print("1. Téléchargement du texte intégral de la Vulgate...")
    try:
        req = urllib.request.Request(URL_VULGATE_JSON, headers={'User-Agent': 'TradiApp/1.0'})
        with urllib.request.urlopen(req) as response:
            data = json.loads(response.read().decode('utf-8'))
    except Exception as e:
        print(f"Erreur lors du téléchargement : {e}")
        sys.exit(1)

    cursor = conn.cursor()
    cursor.execute("DELETE FROM bible_vulgate;")
    conn.commit()

    print("2. Insertion des versets avec les vrais titres latins...")
    total_versets = 0
    buffer = []

    books = data.get("books", [])
    for b in books:
        # CORRECTION : on lit la clé "book" ou "englishName"
        code_livre = b.get("book", "")
        nom_latin = NOMS_LATINS.get(code_livre, b.get("englishName", code_livre))

        chapters = b.get("chapters", [])
        for chapter in chapters:
            chap_num = chapter.get("chapter", 1)
            verses = chapter.get("verses", [])
            for verse in verses:
                v_num = verse.get("number", 1)
                text = verse.get("text", "").strip()
                if text:
                    buffer.append((nom_latin, chap_num, v_num, text))
                    total_versets += 1
                    
                if len(buffer) >= 2000:
                    cursor.executemany(
                        "INSERT INTO bible_vulgate (livre, chapitre, verset, texte_latin) VALUES (?, ?, ?, ?);",
                        buffer
                    )
                    buffer = []

    if buffer:
        cursor.executemany(
            "INSERT INTO bible_vulgate (livre, chapitre, verset, texte_latin) VALUES (?, ?, ?, ?);",
            buffer
        )

    conn.commit()
    print(f"Succès : {total_versets} versets importés avec succès avec leurs vrais titres !")

def main():
    conn = sqlite3.connect(DB_PATH)
    init_tables(conn)
    telecharger_et_inserer(conn)
    conn.close()

if __name__ == "__main__":
    main()
