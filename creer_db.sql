CREATE TABLE IF NOT EXISTS lectures (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    mois INTEGER,
    jour INTEGER,
    fete TEXT NOT NULL,
    classe TEXT,
    couleur TEXT,
    epitre TEXT,
    evangile TEXT,
    commentaire TEXT
);

-- 25 Décembre : Nativité de Notre-Seigneur (Messe du Jour)
INSERT INTO lectures (mois, jour, fete, classe, couleur, epitre, evangile, commentaire) VALUES (
    12, 25,
    'Nativité de Notre-Seigneur Jésus-Christ (Messe du jour)',
    'Ière classe',
    'Blanc',
    'Hebr. 1, 1-12 : "Après avoir autrefois parlé à nos pères par les prophètes..."',
    'Jean 1, 1-14 : "Au commencement était le Verbe, et le Verbe était en Dieu..."',
    'Troisième messe de Noël. Le Verbe s''est fait chair et a habité parmi nous.'
);

-- 27 Décembre : Saint Jean Apôtre
INSERT INTO lectures (mois, jour, fete, classe, couleur, epitre, evangile, commentaire) VALUES (
    12, 27,
    'Saint Jean, Apôtre et Évangéliste',
    'IIe classe',
    'Blanc',
    'Eccli. 15, 1-6 : "Celui qui craint Dieu fera le bien..."',
    'Jean 21, 19-24 : "Jésus dit à Pierre : Suis-moi..."',
    'Le disciple que Jésus aimait, qui reposa sur sa poitrine à la Cène.'
);

-- 6 Janvier : Épiphanie
INSERT INTO lectures (mois, jour, fete, classe, couleur, epitre, evangile, commentaire) VALUES (
    1, 6,
    'Épiphanie de Notre-Seigneur',
    'Ière classe',
    'Blanc',
    'Isaïe 60, 1-6 : "Lève-toi, Jérusalem, et resplendis de lumière..."',
    'Matthieu 2, 1-12 : "Jésus étant né à Bethléem de Juda..."',
    'Manifestation du Christ aux mages venus d''Orient.'
);
