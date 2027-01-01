BEGIN TRANSACTION;

DELETE FROM lectures WHERE code_temporel = 'VIGILE_PENTECOTE';

INSERT INTO lectures (
    mois, jour, code_temporel, fete, classe, couleur,
    epitre_ref, epitre_texte, epitre_latin,
    evangile_ref, evangile_texte, evangile_latin,
    commentaire
) VALUES (
    0, 0, 'VIGILE_PENTECOTE',
    'Sabbato in Vigilia Pentecostes (Vigile de la Pentecôte)',
    'Ière classe', 'Rouge',
    'Léctio Actuum Apostolórum (Ac 19, 1-8)',
    'En ces jours-là, comme Apollos était à Corinthe, Paul, après avoir traversé les hauts plateaux, arriva à Éphèse. Ayant trouvé quelques disciples, il leur dit : « Avez-vous reçu le Saint-Esprit quand vous avez cru ? » Ils lui répondirent : « Nous n''avons même pas entendu dire qu''il y ait un Saint-Esprit. » Il dit : « Quel baptême avez-vous donc reçu ? » Ils répondirent : « Le baptême de Jean. » Alors Paul dit : « Jean a baptisé d''un baptême de pénitence, disant au peuple de croire en celui qui viendrait après lui, c''est-à-dire en Jésus. » Ayant entendu cela, ils furent baptisés au nom du Seigneur Jésus. Et lorsque Paul leur eut imposé les mains, le Saint-Esprit vint sur eux, et ils parlaient en langues et prophétisaient. Ils étaient en tout environ douze hommes.',
    'In diébus illis : Factum est cum Apóllo esset Corínthi, ut Paulus peragrátis superióribus pártibus veníret Éphesum, et inveníret quosdam discípulos : dixítque ad eos : Si Spíritum Sanctum accepístis credéntes ? At illi dixérunt ad eum : Sed neque si Spíritus Sanctus est, audívimus. Ille vero ait : In quo ergo baptizáti estis ? Qui dixérunt : In Joánnis baptísmate. Dixit autem Paulus : Joánnes baptizávit baptísmo pœniténtiæ pópulum, dicens : in eum, qui ventúrus esset post ipsum, ut créderent, hoc est, in Jesum. His audítis, baptizáti sunt in nómine Dómini Jesu. Et cum imposuísset illis manus Paulus, venit Spíritus Sanctus super eos, et loquebántur linguis, et prophetábant. Erant autem omnes viri fere duódecim.',
    'Sequéntia sancti Evangélii secúndum Joánnem (Jn 14, 15-21)',
    'En ce temps-là, Jésus dit à ses disciples : « Si vous m''aimez, gardez mes commandements. Et moi, je prierai le Père, et il vous donnera un autre Paraclet, afin qu''il demeure éternellement avec vous : l''Esprit de vérité, que le monde ne peut recevoir, parce qu''il ne le voit point et ne le connaît point ; mais vous, vous le connaîtrez, parce qu''il demeurera auprès de vous, et qu''il sera en vous. Je ne vous laisserai point orphelins : je viendrai à vous... Celui qui a mes commandements et qui les garde, c''est celui-là qui m''aime. Et celui qui m''aime sera aimé de mon Père ; et moi je l''aimerai, et je me manifesterai à lui. »',
    'In illo témpore : Dixit Jesus discípulis suis : Si dilígitis me, mandáta mea serváte : et ego rogábo Patrem, et álium Paráclitum dabit vobis, ut máneat vobíscum in ætérnum, Spíritum veritátis, quem mundus non potest accípere, quia non videt eum, nec scit eum : vos autem cognoscétis eum, quia apud vos manébit, et in vobis erit. Non relínquam vos órphanos : véniam ad vos... Qui habet mandáta mea, et servat ea : ille est qui díligit me. Qui autem díligit me, diligétur a Patre meo : et ego díligam eum, et manifestábo ei meípsum.',
    'Vigile solennelle de Ière classe. Jour historique d''initiation chrétienne et de baptême des catéchumènes. L''Épître souligne le don du Saint-Esprit conféré par les Apôtres (sacrement de Confirmation), et l''Évangile proclame la venue de l''Esprit d''Adoption filiale.'
);

COMMIT;
