# -*- coding: utf-8 -*-
"""Weitere Gebete zu Titeln, die es schon gibt: gleiche Gruppe, gleicher Titel.
Die App zeigt beim Öffnen eines Titels zufällig eines davon und blättert mit
»Anderes« weiter. Quellen: gemeinfreie Lieder und überlieferte Gebete
(Gerhardt 1647, Claudius 1779, Rinckart 1636, Neander 1680, Knorr von
Rosenroth 1684, Luther 1912 für die Psalmworte) sowie eigene Texte.
Die englischen Fassungen: Winkworth (1855-1863, gemeinfrei) bei den Liedern,
sonst eigene Übertragung.

(Gruppe, Titel, Deutsch, Englisch)"""

GEBETE_MEHR = [
    # ---------- Morgen ----------
    ("Morgen und Abend", "Morgengebet",
     "Wach auf, mein Herz, und singe\n"
     "dem Schöpfer aller Dinge,\n"
     "dem Geber aller Güter,\n"
     "dem frommen Menschenhüter.\n\n"
     "Du willst ein Opfer haben,\n"
     "hier bring ich meine Gaben:\n"
     "mein Weihrauch und mein Widder\n"
     "sind mein Gebet und Lieder.\n\n"
     "Sprich Ja zu meinen Taten,\n"
     "hilf selbst das Beste raten;\n"
     "den Anfang, Mitt und Ende,\n"
     "ach Herr, zum Besten wende.\n\n"
     "Mit Segen mich beschütte,\n"
     "mein Herz sei deine Hütte,\n"
     "dein Wort sei meine Speise,\n"
     "bis ich gen Himmel reise.\n\n"
     "(Paul Gerhardt, 1647)",
     "Awake, my heart, and sing\n"
     "to the Maker of all things,\n"
     "the giver of all good,\n"
     "the faithful keeper of mankind.\n\n"
     "Thou wilt have an offering;\n"
     "here I bring my gifts:\n"
     "my incense and my ram\n"
     "are my prayer and my songs.\n\n"
     "Say yes to what I do,\n"
     "thyself counsel me for the best;\n"
     "beginning, middle and end,\n"
     "O Lord, turn all to good.\n\n"
     "Pour out thy blessing on me,\n"
     "let my heart be thy dwelling,\n"
     "thy word be my food,\n"
     "until I journey home to heaven.\n\n"
     "(Paul Gerhardt, 1647)"),

    ("Morgen und Abend", "Morgengebet",
     "Morgenglanz der Ewigkeit,\n"
     "Licht vom unerschaffnen Lichte,\n"
     "schick uns diese Morgenzeit\n"
     "deine Strahlen ins Gesichte\n"
     "und vertreib durch deine Macht\n"
     "unsre Nacht.\n\n"
     "Deiner Gnade Morgentau\n"
     "fall auf unser matt Gewissen;\n"
     "lass die dürre Lebensau\n"
     "lauter süßen Trost genießen\n"
     "und erquick uns, deine Schar,\n"
     "immerdar.\n\n"
     "(Christian Knorr von Rosenroth, 1684)",
     "Dayspring of eternity,\n"
     "light from the uncreated light,\n"
     "send us in this morning hour\n"
     "thy rays upon our faces,\n"
     "and by thy power drive away\n"
     "our night.\n\n"
     "Let the morning dew of thy grace\n"
     "fall upon our weary conscience;\n"
     "let the parched field of our life\n"
     "taste nothing but sweet comfort,\n"
     "and refresh us, thy flock,\n"
     "for evermore.\n\n"
     "(Christian Knorr von Rosenroth, 1684)"),

    ("Morgen und Abend", "Morgengebet",
     "Gott, ein neuer Tag liegt vor mir, und ich weiß nicht, was er bringt.\n"
     "Ich weiß nur, dass du schon dort bist.\n"
     "Gib mir heute das, was ich brauche: Kraft für die Arbeit,\n"
     "ein freundliches Wort für die Menschen\n"
     "und Ruhe, wenn es eng wird.\n"
     "Was ich nicht schaffe, das lass mich dir überlassen.\n"
     "Was ich schaffe, das lass mich nicht mir selbst zuschreiben.\n"
     "Geh du voran, ich folge dir.\n"
     "Amen.",
     "God, a new day lies before me, and I do not know what it will bring.\n"
     "I only know that thou art already there.\n"
     "Give me today what I need: strength for the work,\n"
     "a kind word for the people I meet,\n"
     "and calm when things get tight.\n"
     "What I cannot manage, let me leave to thee.\n"
     "What I do manage, let me not count as my own doing.\n"
     "Go thou before me; I will follow.\n"
     "Amen."),

    ("Morgen und Abend", "Morgengebet",
     "Lieber Gott, die Nacht ist vorbei,\n"
     "der Tag hat angefangen.\n"
     "Sei bei mir, wo ich gehe und stehe,\n"
     "bei allem, was ich lerne, arbeite und spiele.\n"
     "Hilf mir, dass ich freundlich bin\n"
     "und niemandem wehtue.\n"
     "Behüte alle, die ich lieb habe.\n"
     "Amen.",
     "Dear God, the night is over,\n"
     "the day has begun.\n"
     "Be with me wherever I go and stand,\n"
     "in all that I learn, work and play.\n"
     "Help me to be kind\n"
     "and to hurt no one.\n"
     "Keep safe all those I love.\n"
     "Amen."),

    # ---------- Abend ----------
    ("Morgen und Abend", "Abendgebet",
     "Der Mond ist aufgegangen,\n"
     "die goldnen Sternlein prangen\n"
     "am Himmel hell und klar;\n"
     "der Wald steht schwarz und schweiget,\n"
     "und aus den Wiesen steiget\n"
     "der weiße Nebel wunderbar.\n\n"
     "Gott, lass uns dein Heil schauen,\n"
     "auf nichts Vergänglichs trauen,\n"
     "nicht Eitelkeit uns freun!\n"
     "Lass uns einfältig werden\n"
     "und vor dir hier auf Erden\n"
     "wie Kinder fromm und fröhlich sein!\n\n"
     "Wollst endlich sonder Grämen\n"
     "aus dieser Welt uns nehmen\n"
     "durch einen sanften Tod!\n"
     "Und wenn du uns genommen,\n"
     "lass uns in Himmel kommen,\n"
     "du unser Herr und unser Gott!\n\n"
     "So legt euch denn, ihr Brüder,\n"
     "in Gottes Namen nieder;\n"
     "kalt ist der Abendhauch.\n"
     "Verschon uns, Gott, mit Strafen\n"
     "und lass uns ruhig schlafen\n"
     "und unsern kranken Nachbar auch!\n\n"
     "(Matthias Claudius, 1779)",
     "The moon has risen,\n"
     "the little golden stars shine\n"
     "in the sky bright and clear;\n"
     "the wood stands black and silent,\n"
     "and from the meadows rises\n"
     "the white mist, wonderful.\n\n"
     "God, let us see thy salvation,\n"
     "trust in nothing that passes,\n"
     "take no delight in vanity!\n"
     "Let us become simple\n"
     "and before thee here on earth\n"
     "be devout and glad like children!\n\n"
     "And take us at the last, without grieving,\n"
     "out of this world\n"
     "by a gentle death!\n"
     "And when thou hast taken us,\n"
     "let us come into heaven,\n"
     "thou our Lord and our God!\n\n"
     "So lie down then, my brothers,\n"
     "in the name of God;\n"
     "cold is the evening air.\n"
     "Spare us, God, thy punishments,\n"
     "and let us sleep in peace,\n"
     "and our sick neighbour too!\n\n"
     "(Matthias Claudius, 1779)"),

    ("Morgen und Abend", "Abendgebet",
     "Nun ruhen alle Wälder,\n"
     "Vieh, Menschen, Stadt und Felder,\n"
     "es schläft die ganze Welt;\n"
     "ihr aber, meine Sinnen,\n"
     "auf, auf, ihr sollt beginnen,\n"
     "was eurem Schöpfer wohlgefällt.\n\n"
     "Breit aus die Flügel beide,\n"
     "o Jesu, meine Freude,\n"
     "und nimm dein Küchlein ein.\n"
     "Will Satan mich verschlingen,\n"
     "so lass die Englein singen:\n"
     "Dies Kind soll unverletzet sein.\n\n"
     "Auch euch, ihr meine Lieben,\n"
     "soll heute nicht betrüben\n"
     "kein Unfall noch Gefahr.\n"
     "Gott lass euch selig schlafen,\n"
     "stell euch die güldnen Waffen\n"
     "ums Bett und seiner Engel Schar.\n\n"
     "(Paul Gerhardt, 1647)",
     "Now rest beneath night's shadow\n"
     "the woodland, field, and meadow,\n"
     "the world in slumber lies;\n"
     "but thou, my heart, awake thee,\n"
     "to prayer and song betake thee,\n"
     "let praise to thy Creator rise.\n\n"
     "Lord Jesus, who dost love me,\n"
     "O spread thy wings above me,\n"
     "and shield me from alarm!\n"
     "Though Satan would devour me,\n"
     "let angel guards sing o'er me:\n"
     "This child of God shall meet no harm.\n\n"
     "My loved ones, rest securely,\n"
     "for God this night will surely\n"
     "from peril guard your heads;\n"
     "sweet slumbers may he send you,\n"
     "and bid his hosts attend you,\n"
     "and through the night watch o'er your beds.\n\n"
     "(Paul Gerhardt, 1647; English: Catherine Winkworth)"),

    ("Morgen und Abend", "Abendgebet",
     "Herr, ich bin müde, und der Tag war lang.\n"
     "Manches ist gelungen, manches nicht.\n"
     "Ich lege beides in deine Hand, das Gute und das Halbe.\n"
     "Was mich noch beschäftigt, das darf bis morgen warten,\n"
     "denn du wachst, während ich schlafe.\n"
     "Sei bei denen, die diese Nacht nicht schlafen können:\n"
     "den Kranken, den Wachenden, den Ängstlichen.\n"
     "Und lass mich morgen neu anfangen.\n"
     "Amen.",
     "Lord, I am tired, and the day was long.\n"
     "Some things went well, some did not.\n"
     "I place both in thy hand, the good and the half-done.\n"
     "What still troubles me can wait until tomorrow,\n"
     "for thou keepest watch while I sleep.\n"
     "Be with those who cannot sleep this night:\n"
     "the sick, the watching, the fearful.\n"
     "And let me begin anew tomorrow.\n"
     "Amen."),

    ("Morgen und Abend", "Abendgebet",
     "Ich liege und schlafe ganz mit Frieden;\n"
     "denn allein du, Herr, hilfst mir, dass ich sicher wohne.\n"
     "(Psalm 4,9)\n\n"
     "Bleibe bei uns, Herr, denn es will Abend werden,\n"
     "und der Tag hat sich geneigt.\n"
     "(Lukas 24,29)\n\n"
     "Herr, bleibe bei mir in dieser Nacht.\n"
     "Amen.",
     "I will both lay me down in peace, and sleep:\n"
     "for thou, Lord, only makest me dwell in safety.\n"
     "(Psalm 4:8)\n\n"
     "Abide with us: for it is toward evening,\n"
     "and the day is far spent.\n"
     "(Luke 24:29)\n\n"
     "Lord, abide with me this night.\n"
     "Amen."),

    # ---------- Tisch ----------
    ("Tischgebete", "Vor dem Essen",
     "Aller Augen warten auf dich, Herr,\n"
     "und du gibst ihnen ihre Speise zu seiner Zeit;\n"
     "du tust deine Hand auf\n"
     "und erfüllst alles, was lebt, mit Wohlgefallen.\n"
     "(Psalm 145,15-16)\n\n"
     "Segne, Herr, uns und diese deine Gaben,\n"
     "die wir von deiner Güte empfangen werden.\n"
     "Amen.",
     "The eyes of all wait upon thee;\n"
     "and thou givest them their meat in due season.\n"
     "Thou openest thine hand,\n"
     "and satisfiest the desire of every living thing.\n"
     "(Psalm 145:15-16)\n\n"
     "Bless us, O Lord, and these thy gifts,\n"
     "which we are about to receive from thy bounty.\n"
     "Amen."),

    ("Tischgebete", "Vor dem Essen",
     "Jedes Tierlein hat sein Essen,\n"
     "jedes Blümlein trinkt von dir.\n"
     "Hast auch uns nicht vergessen,\n"
     "lieber Gott, wir danken dir.\n"
     "Amen.",
     "Every creature has its food,\n"
     "every flower drinks from thee.\n"
     "Thou hast not forgotten us either,\n"
     "dear God, we thank thee.\n"
     "Amen."),

    ("Tischgebete", "Vor dem Essen",
     "Herr, wir danken dir für dieses Essen\n"
     "und für alle, die es gesät, geerntet und zubereitet haben.\n"
     "Gib denen, die hungern, Brot,\n"
     "und uns, die wir Brot haben, Hunger nach Gerechtigkeit.\n"
     "Amen.",
     "Lord, we thank thee for this food\n"
     "and for all who sowed, harvested and prepared it.\n"
     "Give bread to those who hunger,\n"
     "and to us, who have bread, a hunger for righteousness.\n"
     "Amen."),

    ("Tischgebete", "Nach dem Essen",
     "Danket dem Herrn, denn er ist freundlich,\n"
     "und seine Güte währet ewiglich.\n"
     "(Psalm 107,1)\n\n"
     "Für Speis und Trank, für alle Gaben\n"
     "sei dir, o Gott, Lob und Dank.\n"
     "Amen.",
     "O give thanks unto the Lord, for he is good:\n"
     "for his mercy endureth for ever.\n"
     "(Psalm 107:1)\n\n"
     "For meat and drink, for every gift,\n"
     "to thee, O God, be praise and thanks.\n"
     "Amen."),

    ("Tischgebete", "Nach dem Essen",
     "Wir sind satt geworden, Herr, und das ist nicht selbstverständlich.\n"
     "Danke für den Tisch, an dem wir sitzen,\n"
     "und für die Menschen, mit denen wir ihn teilen.\n"
     "Lass uns nicht vergessen, wem wir das verdanken.\n"
     "Amen.",
     "We have eaten our fill, Lord, and that is not to be taken for granted.\n"
     "Thank thee for the table at which we sit,\n"
     "and for the people with whom we share it.\n"
     "Let us not forget to whom we owe it.\n"
     "Amen."),

    # ---------- Stoßgebete ----------
    ("Stoßgebete", "In Angst",
     "Der Herr ist mein Licht und mein Heil;\n"
     "vor wem sollte ich mich fürchten?\n"
     "(Psalm 27,1)\n\n"
     "Herr, halte mich.",
     "The Lord is my light and my salvation;\n"
     "whom shall I fear?\n"
     "(Psalm 27:1)\n\n"
     "Lord, hold me."),

    ("Stoßgebete", "In Angst",
     "Wenn ich mich fürchte,\n"
     "so hoffe ich auf dich.\n"
     "(Psalm 56,4)\n\n"
     "Jesus, du bist da.\n"
     "Ich atme ein. Ich atme aus.\n"
     "Du bist da.",
     "What time I am afraid,\n"
     "I will trust in thee.\n"
     "(Psalm 56:3)\n\n"
     "Jesus, thou art here.\n"
     "I breathe in. I breathe out.\n"
     "Thou art here."),

    ("Stoßgebete", "In Not",
     "Aus der Tiefe rufe ich, Herr, zu dir.\n"
     "Herr, höre auf meine Stimme.\n"
     "(Psalm 130,1-2)\n\n"
     "Herr, ich kann nicht mehr. Du kannst.",
     "Out of the depths have I cried unto thee, O Lord.\n"
     "Lord, hear my voice.\n"
     "(Psalm 130:1-2)\n\n"
     "Lord, I cannot go on. Thou canst."),

    ("Stoßgebete", "In Not",
     "Herr, in deine Hände.\n\n"
     "Du siehst, was ich nicht sehe.\n"
     "Du kannst, was ich nicht kann.\n"
     "Hilf.",
     "Lord, into thy hands.\n\n"
     "Thou seest what I do not see.\n"
     "Thou canst do what I cannot.\n"
     "Help."),

    # ---------- Angst und Sorge ----------
    ("Angst und Sorge", "Wenn die Angst kommt",
     "Gott, ich weiß, dass Sorgen nichts ändern,\n"
     "und trotzdem sorge ich mich.\n"
     "Ich denke an morgen, an übermorgen, an alles, was schiefgehen kann.\n"
     "Du sagst: Sorgt nicht für den andern Morgen.\n"
     "Es ist genug, dass ein jeglicher Tag seine eigene Plage habe.\n"
     "Dann gib mir heute, was ich heute brauche,\n"
     "und nimm mir das Morgen aus der Hand.\n"
     "Ich kann es nicht tragen. Du kannst.\n"
     "Amen.",
     "God, I know that worrying changes nothing,\n"
     "and still I worry.\n"
     "I think of tomorrow, and the day after, and everything that could go wrong.\n"
     "Thou sayest: Take no thought for the morrow.\n"
     "Sufficient unto the day is the evil thereof.\n"
     "Then give me today what I need today,\n"
     "and take tomorrow out of my hands.\n"
     "I cannot carry it. Thou canst.\n"
     "Amen."),

    ("Angst und Sorge", "Wenn die Angst kommt",
     "Herr, ich kann nicht schlafen, weil die Gedanken nicht aufhören.\n"
     "Ich drehe alles hin und her und finde keinen Ausweg.\n"
     "Du bist größer als meine Gedanken.\n"
     "Du kennst den Ausweg, auch wenn ich ihn nicht sehe.\n"
     "Ich lege dir hin, was mich quält: (Name), die Sache, die Angst.\n"
     "Nimm es und trag es diese Nacht.\n"
     "Und wenn es morgen noch da ist, dann trag es mit mir.\n"
     "Amen.",
     "Lord, I cannot sleep because the thoughts will not stop.\n"
     "I turn everything over and over and find no way out.\n"
     "Thou art greater than my thoughts.\n"
     "Thou knowest the way out, even when I do not see it.\n"
     "I lay before thee what torments me: (name), the matter, the fear.\n"
     "Take it and carry it this night.\n"
     "And if it is still there tomorrow, then carry it with me.\n"
     "Amen."),

    ("Angst und Sorge", "Um Frieden im Herzen",
     "Herr, mach mich still.\n"
     "Nicht die Stille, die nur die Ohren betrifft,\n"
     "sondern die Stille, in der ich aufhöre, alles selbst halten zu wollen.\n"
     "Du hältst die Welt. Du hältst auch mich.\n"
     "Lass mich das glauben, ein Stück weit, heute.\n"
     "Und gib mir deinen Frieden, der höher ist als alle Vernunft.\n"
     "Amen.",
     "Lord, make me still.\n"
     "Not the stillness that concerns only the ears,\n"
     "but the stillness in which I stop trying to hold everything myself.\n"
     "Thou holdest the world. Thou holdest me too.\n"
     "Let me believe that, a little, today.\n"
     "And give me thy peace, which passeth all understanding.\n"
     "Amen."),

    # ---------- Krankheit ----------
    ("Krankheit", "In Krankheit",
     "Herr, mein Körper ist schwach, und ich habe Angst vor dem, was kommt.\n"
     "Ich weiß nicht, ob ich wieder gesund werde.\n"
     "Aber ich weiß, dass du mich nicht loslässt,\n"
     "im Gesundsein nicht und im Kranksein nicht.\n"
     "Gib mir heute einen guten Augenblick,\n"
     "einen Menschen, der bei mir sitzt,\n"
     "und die Kraft für diesen einen Tag.\n"
     "Mehr brauche ich jetzt nicht.\n"
     "Amen.",
     "Lord, my body is weak, and I am afraid of what is coming.\n"
     "I do not know whether I shall be well again.\n"
     "But I know that thou dost not let me go,\n"
     "not in health and not in sickness.\n"
     "Give me today one good moment,\n"
     "one person who sits with me,\n"
     "and strength for this one day.\n"
     "More I do not need now.\n"
     "Amen."),

    ("Krankheit", "In Krankheit",
     "Heile du mich, Herr, so werde ich heil;\n"
     "hilf du mir, so ist mir geholfen.\n"
     "(Jeremia 17,14)\n\n"
     "Herr, ich bringe dir meinen Körper mit allem, was ihm fehlt,\n"
     "und meine Seele mit allem, was sie fürchtet.\n"
     "Du hast die Kranken angerührt. Rühre auch mich an.\n"
     "Und wenn du anders heilst, als ich es mir wünsche,\n"
     "dann lass mich dir trotzdem vertrauen.\n"
     "Amen.",
     "Heal me, O Lord, and I shall be healed;\n"
     "save me, and I shall be saved.\n"
     "(Jeremiah 17:14)\n\n"
     "Lord, I bring thee my body with all that ails it,\n"
     "and my soul with all that it fears.\n"
     "Thou didst touch the sick. Touch me also.\n"
     "And if thou healest otherwise than I wish,\n"
     "then let me trust thee nonetheless.\n"
     "Amen."),

    ("Krankheit", "Für einen kranken Menschen",
     "Herr, ich denke an (Name), und ich kann nichts tun.\n"
     "Ich kann nicht heilen, nicht die Schmerzen nehmen, nicht die Angst.\n"
     "Aber ich kann dich bitten, und das tue ich.\n"
     "Sei bei (Name) in dieser Stunde.\n"
     "Gib Kraft, wo die Kraft ausgeht,\n"
     "Ruhe, wo die Angst groß ist,\n"
     "und Menschen, die bleiben.\n"
     "Und halte mich, dass ich nicht die Hoffnung verliere.\n"
     "Amen.",
     "Lord, I think of (name), and there is nothing I can do.\n"
     "I cannot heal, cannot take away the pain, nor the fear.\n"
     "But I can ask thee, and that I do.\n"
     "Be with (name) in this hour.\n"
     "Give strength where strength runs out,\n"
     "calm where the fear is great,\n"
     "and people who stay.\n"
     "And hold me, that I do not lose hope.\n"
     "Amen."),

    # ---------- Trauer ----------
    ("Trauer", "In der Trauer",
     "Herr, es tut so weh.\n"
     "Ich erwarte nicht, dass du es wegnimmst.\n"
     "Ich bitte nur, dass du es mit mir aushältst.\n"
     "Du hast selbst geweint am Grab deines Freundes.\n"
     "Du weißt, wie das ist.\n"
     "Bleib bei mir in den leeren Stunden,\n"
     "und lass mich eines Tages wieder atmen können.\n"
     "Amen.",
     "Lord, it hurts so much.\n"
     "I do not expect thee to take it away.\n"
     "I only ask that thou endure it with me.\n"
     "Thou thyself didst weep at the grave of thy friend.\n"
     "Thou knowest what it is like.\n"
     "Stay with me in the empty hours,\n"
     "and let me one day be able to breathe again.\n"
     "Amen."),

    ("Trauer", "In der Trauer",
     "Der Herr ist nahe bei denen, die zerbrochnes Herzens sind,\n"
     "und hilft denen, die ein zerschlagen Gemüt haben.\n"
     "(Psalm 34,19)\n\n"
     "Gott, ich habe keine Worte mehr.\n"
     "Nimm mein Schweigen als Gebet.\n"
     "Amen.",
     "The Lord is nigh unto them that are of a broken heart;\n"
     "and saveth such as be of a contrite spirit.\n"
     "(Psalm 34:18)\n\n"
     "God, I have no words left.\n"
     "Take my silence as a prayer.\n"
     "Amen."),

    # ---------- Not und Gefahr ----------
    ("Not und Gefahr", "In Not und Gefahr",
     "Gott, es ist ernst, und ich habe Angst.\n"
     "Ich weiß nicht, ob wir das schaffen.\n"
     "Aber ich weiß, dass du schon durch schlimmere Nächte geführt hast.\n"
     "Gib uns jetzt, was wir brauchen:\n"
     "einen klaren Kopf, ruhige Hände, ein Wort zur rechten Zeit.\n"
     "Lass uns zusammenhalten und niemanden zurücklassen.\n"
     "Und wenn wir nichts mehr tun können,\n"
     "dann lass uns wissen, dass wir in deiner Hand sind.\n"
     "Amen.",
     "God, it is serious, and I am afraid.\n"
     "I do not know whether we shall make it.\n"
     "But I know that thou hast led through worse nights before.\n"
     "Give us now what we need:\n"
     "a clear head, steady hands, a word at the right time.\n"
     "Let us hold together and leave no one behind.\n"
     "And when we can do nothing more,\n"
     "then let us know that we are in thy hand.\n"
     "Amen."),

    ("Not und Gefahr", "In Not und Gefahr",
     "Der Herr ist mein Hirte, mir wird nichts mangeln.\n"
     "Und ob ich schon wanderte im finstern Tal,\n"
     "fürchte ich kein Unglück; denn du bist bei mir,\n"
     "dein Stecken und dein Stab trösten mich.\n"
     "(Psalm 23,1.4)\n\n"
     "Herr, geh du voran durch dieses Tal.\n"
     "Ich gehe hinter dir her.\n"
     "Amen.",
     "The Lord is my shepherd; I shall not want.\n"
     "Yea, though I walk through the valley of the shadow of death,\n"
     "I will fear no evil: for thou art with me;\n"
     "thy rod and thy staff they comfort me.\n"
     "(Psalm 23:1,4)\n\n"
     "Lord, go thou before me through this valley.\n"
     "I will walk behind thee.\n"
     "Amen."),

    ("Not und Gefahr", "Reisesegen",
     "Der Herr behüte deinen Ausgang und Eingang\n"
     "von nun an bis in Ewigkeit.\n"
     "(Psalm 121,8)\n\n"
     "Gott, du warst mit Abraham auf seinem Weg\n"
     "und mit deinem Volk in der Wüste.\n"
     "Sei mit uns auf dieser Reise.\n"
     "Bewahre uns vor Unfall und Gefahr,\n"
     "gib uns Geduld unterwegs und Freude am Ziel,\n"
     "und bring uns gesund nach Hause.\n"
     "Amen.",
     "The Lord shall preserve thy going out and thy coming in\n"
     "from this time forth, and even for evermore.\n"
     "(Psalm 121:8)\n\n"
     "God, thou wast with Abraham on his way\n"
     "and with thy people in the wilderness.\n"
     "Be with us on this journey.\n"
     "Keep us from accident and danger,\n"
     "give us patience on the road and joy at the goal,\n"
     "and bring us safely home.\n"
     "Amen."),

    # ---------- Arbeit ----------
    ("Arbeit und Entscheidungen", "Vor der Arbeit",
     "Herr, ich habe keine Lust auf das, was heute vor mir liegt.\n"
     "Du weißt das. Ich sage es dir trotzdem.\n"
     "Hilf mir, dass ich anfange, auch ohne Lust,\n"
     "und dass ich es ordentlich mache, auch wenn keiner hinsieht.\n"
     "Lass mich freundlich bleiben zu denen, die mit mir arbeiten,\n"
     "und lass mich am Abend sagen können: Es war gut so.\n"
     "Amen.",
     "Lord, I have no desire for what lies before me today.\n"
     "Thou knowest that. I tell thee anyway.\n"
     "Help me to begin, even without desire,\n"
     "and to do it properly, even when no one is watching.\n"
     "Let me stay kind to those who work with me,\n"
     "and let me say in the evening: It was good.\n"
     "Amen."),

    ("Arbeit und Entscheidungen", "Vor einer Entscheidung",
     "Herr, ich muss mich entscheiden, und ich sehe nicht klar.\n"
     "Beide Wege haben etwas für sich, beide machen mir Angst.\n"
     "Du siehst weiter als ich.\n"
     "Gib mir ein ruhiges Herz, damit ich hören kann,\n"
     "und den Mut, dann auch zu gehen.\n"
     "Und wenn ich mich irre, dann führe mich zurück.\n"
     "Du kannst auch aus Umwegen Wege machen.\n"
     "Amen.",
     "Lord, I must decide, and I do not see clearly.\n"
     "Both ways have something in their favour, both frighten me.\n"
     "Thou seest further than I.\n"
     "Give me a quiet heart, that I may listen,\n"
     "and the courage then to go.\n"
     "And if I err, lead me back.\n"
     "Thou canst make ways even out of detours.\n"
     "Amen."),

    # ---------- Dank ----------
    ("Dank", "Dankgebet",
     "Nun danket alle Gott\n"
     "mit Herzen, Mund und Händen,\n"
     "der große Dinge tut\n"
     "an uns und allen Enden,\n"
     "der uns von Mutterleib\n"
     "und Kindesbeinen an\n"
     "unzählig viel zugut\n"
     "bis hierher hat getan.\n\n"
     "Der ewig reiche Gott\n"
     "woll uns bei unserm Leben\n"
     "ein immer fröhlich Herz\n"
     "und edlen Frieden geben\n"
     "und uns in seiner Gnad\n"
     "erhalten fort und fort\n"
     "und uns aus aller Not\n"
     "erlösen hier und dort.\n\n"
     "(Martin Rinckart, 1636)",
     "Now thank we all our God,\n"
     "with heart and hands and voices,\n"
     "who wondrous things hath done,\n"
     "in whom his world rejoices;\n"
     "who from our mothers' arms\n"
     "hath blessed us on our way\n"
     "with countless gifts of love,\n"
     "and still is ours today.\n\n"
     "O may this bounteous God\n"
     "through all our life be near us,\n"
     "with ever joyful hearts\n"
     "and blessed peace to cheer us;\n"
     "and keep us in his grace,\n"
     "and guide us when perplexed,\n"
     "and free us from all ills\n"
     "in this world and the next.\n\n"
     "(Martin Rinckart, 1636; English: Catherine Winkworth)"),

    ("Dank", "Dankgebet",
     "Lobe den Herren, den mächtigen König der Ehren,\n"
     "meine geliebete Seele, das ist mein Begehren.\n"
     "Kommet zuhauf, Psalter und Harfe, wacht auf,\n"
     "lasset den Lobgesang hören!\n\n"
     "Lobe den Herren, der künstlich und fein dich bereitet,\n"
     "der dir Gesundheit verliehen, dich freundlich geleitet.\n"
     "In wieviel Not hat nicht der gnädige Gott\n"
     "über dir Flügel gebreitet!\n\n"
     "Lobe den Herren, was in mir ist, lobe den Namen.\n"
     "Alles, was Odem hat, lobe mit Abrahams Samen.\n"
     "Er ist dein Licht, Seele, vergiss es ja nicht.\n"
     "Lobende, schließe mit Amen!\n\n"
     "(Joachim Neander, 1680)",
     "Praise to the Lord, the Almighty, the King of creation!\n"
     "O my soul, praise him, for he is thy health and salvation!\n"
     "All ye who hear, now to his temple draw near;\n"
     "join me in glad adoration!\n\n"
     "Praise to the Lord, who hath fearfully, wondrously made thee,\n"
     "health hath vouchsafed and, when heedlessly falling, hath stayed thee.\n"
     "What need or grief ever hath failed of relief?\n"
     "Wings of his mercy did shade thee.\n\n"
     "Praise to the Lord! O let all that is in me adore him!\n"
     "All that hath life and breath, come now with praises before him!\n"
     "Let the Amen sound from his people again:\n"
     "gladly for aye we adore him.\n\n"
     "(Joachim Neander, 1680; English: Catherine Winkworth)"),

    ("Dank", "Dankgebet",
     "Gott, heute ist nichts Besonderes passiert,\n"
     "und genau dafür danke ich dir.\n"
     "Kein Unglück, keine schlechte Nachricht, kein Streit.\n"
     "Ein gewöhnlicher Tag mit Essen, Arbeit und Schlaf.\n"
     "Ich merke erst, wie kostbar das ist, wenn es fehlt.\n"
     "Lass mich es heute merken, solange es da ist.\n"
     "Amen.",
     "God, nothing special happened today,\n"
     "and for exactly that I thank thee.\n"
     "No misfortune, no bad news, no quarrel.\n"
     "An ordinary day with food, work and sleep.\n"
     "I only notice how precious that is when it is missing.\n"
     "Let me notice it today, while it is here.\n"
     "Amen."),

    # ---------- Familie ----------
    ("Familie", "Für die Kinder",
     "Herr, ich lege dir meine Kinder hin, eines nach dem anderen.\n"
     "Du kennst sie besser als ich.\n"
     "Behüte sie, wo ich nicht bin, und dort, wo ich nicht hinsehe.\n"
     "Gib ihnen gute Freunde, gute Lehrer und einen festen Grund.\n"
     "Und wenn sie eigene Wege gehen, die ich nicht verstehe,\n"
     "dann geh du mit ihnen.\n"
     "Amen.",
     "Lord, I lay my children before thee, one after the other.\n"
     "Thou knowest them better than I.\n"
     "Keep them where I am not, and where I am not looking.\n"
     "Give them good friends, good teachers and a firm ground.\n"
     "And when they go their own ways, which I do not understand,\n"
     "then go thou with them.\n"
     "Amen."),

    ("Familie", "Für die Familie",
     "Herr, segne dieses Haus und alle, die darin wohnen.\n"
     "Gib uns Geduld miteinander, wenn wir uns auf die Nerven gehen,\n"
     "und ein gutes Wort, wenn eines fehlt.\n"
     "Lass uns einander verzeihen, bevor die Sonne untergeht.\n"
     "Und lass uns nicht vergessen, dass du der Dritte im Haus bist.\n"
     "Amen.",
     "Lord, bless this house and all who live in it.\n"
     "Give us patience with one another when we get on each other's nerves,\n"
     "and a good word when one is missing.\n"
     "Let us forgive one another before the sun goes down.\n"
     "And let us not forget that thou art the third in the house.\n"
     "Amen."),
]
