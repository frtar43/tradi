CREATE TABLE IF NOT EXISTS neo_vulgate (
    id INTEGER PRIMARY KEY AUTOINCREMENT,
    reference TEXT NOT NULL,
    texte_latin TEXT NOT NULL,
    regle_grammaire TEXT NOT NULL
);

INSERT INTO neo_vulgate (reference, texte_latin, regle_grammaire) VALUES
(
    'Actus Apostolorum 2, 3-4',
    'Et apparuerunt illis dispertitae linguae tamquam ignis, seditque supra singulos eorum, et repleti sunt omnes Spiritu Sancto et coeperunt loqui aliis linguis, prout Spiritus dabat eloqui illis.',
    'Grammaire : Ablatif de moyen sans préposition (« Spiritu Sancto ») après le verbe de remplissage « repleri » (être rempli de).'
),
(
    'Evangelium secundum Ioannem 1, 1-3',
    'In principio erat Verbum, et Verbum erat apud Deum, et Deus erat Verbum. Hoc erat in principio apud Deum. Omnia per ipsum facta sunt, et sine ipso factum est nihil, quod factum est.',
    'Grammaire : Accord de l''attribut du sujet au neutre (« Omnia facta sunt ») : les nominatifs neutres pluriels prennent un verbe au pluriel en latin, contrairement au grec archaïque.'
),
(
    'Epistula ad Romanos 8, 31-32',
    'Quid ergo dicemus ad haec? Si Deus pro nobis, quis contra nos? Qui etiam proprio Filio suo non pepercit, sed pro nobis omnibus tradidit illum, quomodo non etiam cum illo omnia nobis donabit?',
    'Grammaire : Emploi du verbe « parcere » (épargner) suivi du datif d''attribution (« proprio Filio suo ») : certains verbes d''attitude morale commandent le datif.'
);
