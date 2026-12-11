#include "core/i18n.hpp"

namespace {
Lang g_lang = Lang::En;

struct Row {
    Str id;
    const char* text[kLangCount];  // En, Pt, Es, Fr, De, It, Nl, Ru
};

// clang-format off
const Row kRows[] = {
    {S_TabButtons, {"Buttons", "Botões", "Botones", "Boutons", "Tasten", "Pulsanti", "Knoppen", "Кнопки"}},
    {S_TabSticks, {"Sticks", "Analógicos", "Palancas", "Sticks", "Sticks", "Levette", "Sticks", "Стики"}},
    {S_TabMotion, {"Motion", "Movimento", "Movimiento", "Mouvement", "Bewegung", "Movimento", "Beweging", "Движение"}},
    {S_TabPointer, {"Pointer/Touch", "Ponteiro/Toque", "Puntero/Táctil", "Pointeur/Tactile", "Zeiger/Touch", "Puntatore/Touch", "Aanwijzer/Touch", "Указатель"}},
    {S_TabBattery, {"Battery & Rumble", "Bateria e Vibração", "Batería y vibración", "Batterie et vibration", "Akku & Vibration", "Batteria e vibrazione", "Batterij & trillen", "Батарея и вибрация"}},
    {S_TabSound, {"Sound", "Som", "Sonido", "Son", "Ton", "Audio", "Geluid", "Звук"}},
    {S_TabCamera, {"Camera", "Câmera", "Cámara", "Caméra", "Kamera", "Fotocamera", "Camera", "Камера"}},
    {S_TabData, {"Data", "Dados", "Datos", "Données", "Daten", "Dati", "Gegevens", "Данные"}},

    {S_NoController, {"No controller connected", "Nenhum controle conectado", "Ningún mando conectado", "Aucune manette connectée", "Kein Controller verbunden", "Nessun controller connesso", "Geen controller verbonden", "Контроллер не подключён"}},
    {S_NoControllerHint, {"Turn on a controller or press SYNC", "Ligue um controle ou aperte SYNC", "Enciende un mando o pulsa SYNC", "Allumez une manette ou appuyez sur SYNC", "Controller einschalten oder SYNC drücken", "Accendi un controller o premi SYNC", "Zet een controller aan of druk op SYNC", "Включите контроллер или нажмите SYNC"}},
    {S_ImageMissing, {"Image not found", "Imagem não encontrada", "Imagen no encontrada", "Image introuvable", "Bild nicht gefunden", "Immagine non trovata", "Afbeelding niet gevonden", "Изображение не найдено"}},

    {S_Tested, {"Tested %d/%d", "Testados %d/%d", "Probados %d/%d", "Testés %d/%d", "Getestet %d/%d", "Testati %d/%d", "Getest %d/%d", "Проверено %d/%d"}},
    {S_Reset, {"Reset", "Zerar", "Reiniciar", "Réinit.", "Reset", "Azzera", "Reset", "Сброс"}},
    {S_GreenHint, {"Green = already pressed", "Verde = já apertado", "Verde = ya pulsado", "Vert = déjà appuyé", "Grün = schon gedrückt", "Verde = già premuto", "Groen = al ingedrukt", "Зелёный = нажата"}},

    {S_Up, {"Up", "Cima", "Arriba", "Haut", "Hoch", "Su", "Omhoog", "Вверх"}},
    {S_Down, {"Down", "Baixo", "Abajo", "Bas", "Runter", "Giù", "Omlaag", "Вниз"}},
    {S_Left, {"Left", "Esq.", "Izq.", "Gauche", "Links", "Sin.", "Links", "Влево"}},
    {S_Right, {"Right", "Dir.", "Der.", "Droite", "Rechts", "Des.", "Rechts", "Вправо"}},
    {S_Unknown, {"Unknown", "Desconhecido", "Desconocido", "Inconnu", "Unbekannt", "Sconosciuto", "Onbekend", "Неизвестно"}},

    {S_NoSticks, {"This controller has no sticks.", "Este controle não tem analógicos.", "Este mando no tiene palancas.", "Cette manette n'a pas de sticks.", "Dieser Controller hat keine Sticks.", "Questo controller non ha levette.", "Deze controller heeft geen sticks.", "У контроллера нет стиков."}},
    {S_StickLeft, {"Left", "Esquerdo", "Izquierda", "Gauche", "Links", "Sinistra", "Links", "Левый"}},
    {S_StickRight, {"Right", "Direito", "Derecha", "Droit", "Rechts", "Destra", "Rechts", "Правый"}},
    {S_Stick, {"Stick", "Analógico", "Palanca", "Stick", "Stick", "Levetta", "Stick", "Стик"}},
    {S_MaxRadius, {"Max radius", "Raio máx", "Radio máx", "Rayon max", "Max. Radius", "Raggio max", "Max. straal", "Макс. радиус"}},
    {S_Drift, {"Drift", "Deriva", "Deriva", "Dérive", "Drift", "Deriva", "Drift", "Дрейф"}},
    {S_RangeX, {"Range X", "Faixa X", "Rango X", "Plage X", "Bereich X", "Escursione X", "Bereik X", "Диап. X"}},
    {S_RangeY, {"Range Y", "Faixa Y", "Rango Y", "Plage Y", "Bereich Y", "Escursione Y", "Bereik Y", "Диап. Y"}},
    {S_RestHint, {"Yellow = rest point", "Amarelo = ponto de repouso", "Amarillo = reposo", "Jaune = repos", "Gelb = Ruhepunkt", "Giallo = riposo", "Geel = rustpunt", "Жёлтый = покой"}},
    {S_Roundness, {"Roundness", "Redondeza", "Redondez", "Rondeur", "Rundheit", "Rotondità", "Rondheid", "Округлость"}},
    {S_GateHint, {"Spin along the edge to trace the gate", "Gire na borda para desenhar o curso", "Gira por el borde para trazar el recorrido", "Tournez au bord pour tracer le contour", "Am Rand drehen, um die Form zu zeichnen", "Ruota sul bordo per tracciare il contorno", "Draai langs de rand voor de vorm", "Вращайте по краю, чтобы обвести контур"}},

    {S_Gyro, {"Gyroscope", "Giroscópio", "Giroscopio", "Gyroscope", "Gyroskop", "Giroscopio", "Gyroscoop", "Гироскоп"}},
    {S_Accel, {"Accelerometer", "Acelerômetro", "Acelerómetro", "Accéléromètre", "Beschleunigung", "Accelerometro", "Versnellingsmeter", "Акселерометр"}},
    {S_NunchukAccel, {"Nunchuk accelerometer", "Acelerômetro do Nunchuk", "Acelerómetro del Nunchuk", "Accéléromètre du Nunchuk", "Nunchuk-Beschleunigung", "Accelerometro del Nunchuk", "Versnellingsmeter Nunchuk", "Акселерометр Nunchuk"}},
    {S_TiltOnlyShort, {"tilt only", "só inclinação", "solo inclinación", "inclinaison seule", "nur Neigung", "solo inclinazione", "alleen kantelen", "только наклон"}},
    {S_NeedsMotionPlus, {"Gyroscope: needs a Wii MotionPlus.", "Giroscópio: precisa de um Wii MotionPlus.", "Giroscopio: requiere un Wii MotionPlus.", "Gyroscope : Wii MotionPlus requis.", "Gyroskop: Wii MotionPlus nötig.", "Giroscopio: serve un Wii MotionPlus.", "Gyroscoop: Wii MotionPlus nodig.", "Гироскоп: нужен Wii MotionPlus."}},
    {S_NoGyro, {"No gyroscope on this controller", "Este controle não tem giroscópio", "Este mando no tiene giroscopio", "Pas de gyroscope sur cette manette", "Kein Gyroskop vorhanden", "Nessun giroscopio", "Geen gyroscoop", "Нет гироскопа"}},
    {S_NoAccel, {"No accelerometer on this controller", "Este controle não tem acelerômetro", "Este mando no tiene acelerómetro", "Pas d'accéléromètre", "Kein Beschleunigungssensor", "Nessun accelerometro", "Geen versnellingsmeter", "Нет акселерометра"}},

    {S_TouchScreen, {"Touch screen", "Tela de toque", "Pantalla táctil", "Écran tactile", "Touchscreen", "Touch screen", "Touchscreen", "Сенсорный экран"}},
    {S_IRPointer, {"IR pointer", "Ponteiro IR", "Puntero IR", "Pointeur IR", "IR-Zeiger", "Puntatore IR", "IR-aanwijzer", "ИК-указатель"}},
    {S_NoPointer, {"No pointer or touch on this controller.", "Este controle não tem ponteiro nem toque.", "Este mando no tiene puntero ni táctil.", "Ni pointeur ni tactile ici.", "Weder Zeiger noch Touch vorhanden.", "Nessun puntatore né touch.", "Geen aanwijzer of touch.", "Нет указателя и сенсора."}},
    {S_Position, {"Position", "Posição", "Posición", "Position", "Position", "Posizione", "Positie", "Позиция"}},
    {S_NoTouch, {"no touch", "sem toque", "sin toque", "aucun contact", "keine Berührung", "nessun tocco", "geen aanraking", "нет касания"}},
    {S_TouchHint1, {"Touch every corner of the screen.", "Toque em todos os cantos da tela.", "Toca todas las esquinas de la pantalla.", "Touchez chaque coin de l'écran.", "Alle Ecken des Bildschirms antippen.", "Tocca ogni angolo dello schermo.", "Tik op elke hoek van het scherm.", "Коснитесь каждого угла экрана."}},
    {S_TouchHint2, {"The dot must follow the stylus.", "O ponto deve seguir a caneta.", "El punto debe seguir al lápiz.", "Le point doit suivre le stylet.", "Der Punkt muss dem Stift folgen.", "Il punto deve seguire il pennino.", "De stip moet de stylus volgen.", "Точка должна следовать за стилусом."}},

    {S_IROff, {"IR off screen", "IR fora da tela", "IR fuera de pantalla", "IR hors écran", "IR außerhalb", "IR fuori schermo", "IR buiten beeld", "ИК вне экрана"}},
    {S_Pointer, {"Pointer", "Ponteiro", "Puntero", "Pointeur", "Zeiger", "Puntatore", "Aanwijzer", "Указатель"}},
    {S_NoSignal, {"no signal", "sem sinal", "sin señal", "aucun signal", "kein Signal", "nessun segnale", "geen signaal", "нет сигнала"}},
    {S_SensorBarHint, {"Point at the Sensor Bar or the GamePad.", "Aponte para a Sensor Bar ou o GamePad.", "Apunta a la barra de sensores o al GamePad.", "Visez la Sensor Bar ou le GamePad.", "Auf Sensorleiste oder GamePad zielen.", "Punta alla Sensor Bar o al GamePad.", "Richt op de Sensor Bar of de GamePad.", "Направьте на сенсор-бар или GamePad."}},

    {S_BatteryRumble, {"Battery and rumble", "Bateria e Vibração", "Batería y vibración", "Batterie et vibration", "Akku und Vibration", "Batteria e vibrazione", "Batterij en trilling", "Батарея и вибрация"}},
    {S_BatFull, {"Full", "Cheia", "Llena", "Pleine", "Voll", "Piena", "Vol", "Полная"}},
    {S_BatGood, {"Good", "Boa", "Buena", "Bonne", "Gut", "Buona", "Goed", "Хорошая"}},
    {S_BatMedium, {"Medium", "Média", "Media", "Moyenne", "Mittel", "Media", "Half", "Средняя"}},
    {S_BatLow, {"Low", "Baixa", "Baja", "Faible", "Niedrig", "Bassa", "Laag", "Низкая"}},
    {S_BatCritical, {"Critical", "Crítica", "Crítica", "Critique", "Kritisch", "Critica", "Kritiek", "Критическая"}},
    {S_BatUnknown, {"Unknown", "Desconhecida", "Desconocida", "Inconnue", "Unbekannt", "Sconosciuta", "Onbekend", "Неизвестно"}},
    {S_Level, {"Level %d of %d", "Nível %d de %d", "Nivel %d de %d", "Niveau %d sur %d", "Stufe %d von %d", "Livello %d di %d", "Niveau %d van %d", "Уровень %d из %d"}},
    {S_LevelNotRead, {"Level not read yet", "Nível ainda não lido", "Nivel aún no leído", "Niveau pas encore lu", "Stufe noch nicht gelesen", "Livello non ancora letto", "Niveau nog niet gelezen", "Уровень ещё не прочитан"}},
    {S_Rumble, {"Rumble", "Vibração", "Vibración", "Vibration", "Vibration", "Vibrazione", "Trilling", "Вибрация"}},
    {S_Stop, {"Stop", "Parar", "Parar", "Arrêter", "Stopp", "Ferma", "Stop", "Стоп"}},
    {S_RumbleShort, {"Short", "Curta", "Corta", "Courte", "Kurz", "Breve", "Kort", "Короткая"}},
    {S_RumbleLong, {"Long", "Longa", "Larga", "Longue", "Lang", "Lunga", "Lang", "Длинная"}},
    {S_RumblePulse, {"Pulse", "Pulsar", "Pulsos", "Pulsée", "Pulsierend", "Pulsata", "Pulserend", "Пульс"}},
    {S_Rumbling, {"Rumbling... %.1f s", "Vibrando... %.1f s", "Vibrando... %.1f s", "Vibre... %.1f s", "Vibriert... %.1f s", "Vibra... %.1f s", "Trilt... %.1f s", "Вибрация... %.1f с"}},
    {S_RumbleHint, {"Felt the motor? Then it works.", "Sentiu o motor? Então está OK.", "¿Notas el motor? Funciona.", "Moteur senti ? Il fonctionne.", "Motor gespürt? Er funktioniert.", "Senti il motore? Funziona.", "Motor gevoeld? Hij werkt.", "Чувствуете мотор? Он исправен."}},
    {S_BatteryTip1, {"Tip: test with a full and a low battery", "Dica: teste com a bateria cheia e baixa", "Consejo: prueba con batería llena y baja", "Astuce : testez batterie pleine et faible", "Tipp: mit vollem und leerem Akku testen", "Consiglio: prova a batteria piena e scarica", "Tip: test met volle en lege batterij", "Совет: проверьте при полном и низком заряде"}},
    {S_BatteryTip2, {"to see if the controller turns off.", "para ver se o controle desliga.", "para ver si el mando se apaga.", "pour voir si la manette s'éteint.", "um Abschalten zu erkennen.", "per vedere se si spegne.", "om te zien of hij uitvalt.", "чтобы увидеть, не выключается ли."}},

    {S_Controller, {"Controller", "Controle", "Mando", "Manette", "Controller", "Controller", "Controller", "Контроллер"}},
    {S_Channel, {"Channel", "Canal", "Canal", "Canal", "Kanal", "Canale", "Kanaal", "Канал"}},
    {S_ReadRate, {"Read rate", "Taxa de leitura", "Frecuencia", "Fréquence", "Abtastrate", "Frequenza", "Frequentie", "Частота"}},
    {S_Samples, {"Samples", "Amostras", "Muestras", "Échantillons", "Samples", "Campioni", "Samples", "Сэмплы"}},
    {S_ConnectedFor, {"Connected for", "Conectado há", "Conectado hace", "Connecté depuis", "Verbunden seit", "Connesso da", "Verbonden sinds", "Подключён"}},
    {S_Extension, {"Extension (hex)", "Extensão (hex)", "Extensión (hex)", "Extension (hex)", "Erweiterung (hex)", "Estensione (hex)", "Uitbreiding (hex)", "Расширение (hex)"}},
    {S_RawButtons, {"Raw buttons", "Botões brutos", "Botones (raw)", "Boutons bruts", "Rohe Tasten", "Pulsanti raw", "Ruwe knoppen", "Кнопки (raw)"}},
    {S_ButtonsUsed, {"Buttons used", "Botões já usados", "Botones usados", "Boutons utilisés", "Benutzte Tasten", "Pulsanti usati", "Gebruikte knoppen", "Нажатые кнопки"}},
    {S_Yes, {"yes", "sim", "sí", "oui", "ja", "sì", "ja", "да"}},
    {S_No, {"no", "não", "no", "non", "nein", "no", "nee", "нет"}},
    {S_StatsHint1, {"A low rate or dropped samples means", "Taxa baixa ou queda nas amostras indica", "Frecuencia baja o pérdidas indican", "Fréquence basse ou pertes =", "Niedrige Rate oder Aussetzer =", "Frequenza bassa o perdite =", "Lage frequentie of uitval =", "Низкая частота или потери ="}},
    {S_StatsHint2, {"interference or a connection problem.", "interferência ou problema de conexão.", "interferencias o mala conexión.", "interférences ou mauvaise connexion.", "Störung oder Verbindungsproblem.", "interferenze o problemi di connessione.", "storing of verbindingsprobleem.", "помехи или плохая связь."}},
    {S_Disconnected, {"Disconnected", "Desconectado", "Desconectado", "Déconnectée", "Getrennt", "Disconnesso", "Verbinding verbroken", "Отключён"}},
    {S_DisconnectedHint, {"Reconnect it or use another controller", "Reconecte ou use outro controle", "Reconéctalo o usa otro mando", "Reconnectez-la ou utilisez une autre manette", "Neu verbinden oder anderen Controller nutzen", "Ricollegalo o usa un altro controller", "Verbind opnieuw of gebruik een andere", "Подключите снова или возьмите другой"}},
    {S_Covered, {"Covered %.0f%%", "Coberto %.0f%%", "Cubierto %.0f%%", "Couvert %.0f%%", "Abgedeckt %.0f%%", "Coperto %.0f%%", "Bedekt %.0f%%", "Покрыто %.0f%%"}},
    {S_Music, {"Music", "Música", "Música", "Musique", "Musik", "Musica", "Muziek", "Музыка"}},
    {S_On, {"On", "Lig.", "Sí", "Oui", "An", "Sì", "Aan", "Вкл"}},
    {S_Off, {"Off", "Desl.", "No", "Non", "Aus", "No", "Uit", "Выкл"}},
    {S_SpeakerTest, {"Speaker test", "Teste de alto-falantes", "Prueba de altavoces", "Test des haut-parleurs", "Lautsprechertest", "Test altoparlanti", "Speakertest", "Проверка динамиков"}},
    {S_Side, {"Side", "Lado", "Lado", "Côté", "Seite", "Lato", "Kant", "Сторона"}},
    {S_Both, {"Both", "Ambos", "Ambos", "Les deux", "Beide", "Entrambi", "Beide", "Оба"}},
    {S_Tone, {"Sound", "Som", "Sonido", "Son", "Ton", "Suono", "Geluid", "Звук"}},
    {S_Beep, {"Beep", "Bipe", "Pitido", "Bip", "Piep", "Bip", "Piep", "Писк"}},
    {S_Sweep, {"Sweep", "Varredura", "Barrido", "Balayage", "Sweep", "Sweep", "Sweep", "Свип"}},
    {S_Play, {"Play", "Tocar", "Reproducir", "Jouer", "Abspielen", "Riproduci", "Afspelen", "Играть"}},
    {S_SoundHint1, {"Both sides should sound clean and equal.", "Os dois lados devem soar limpos e iguais.", "Ambos lados deben sonar limpios e iguales.", "Les deux côtés doivent sonner net et pareil.", "Beide Seiten sauber und gleich laut.", "I due lati devono suonare puliti e uguali.", "Beide kanten zuiver en even luid.", "Обе стороны должны звучать чисто и ровно."}},
    {S_SoundHint2, {"Crackle or buzz in the sweep = bad speaker.", "Chiado ou zumbido na varredura = defeito.", "Chasquidos o zumbido en el barrido = avería.", "Grésillement pendant le balayage = défaut.", "Knistern oder Brummen im Sweep = Defekt.", "Crepitii o ronzii nello sweep = difetto.", "Kraken of brommen in de sweep = defect.", "Треск или гул при свипе = неисправность."}},
    {S_MusicPaused, {"Music is paused on this tab.", "A música pausa nesta aba.", "La música se pausa en esta pestaña.", "Musique en pause sur cet onglet.", "Musik pausiert in diesem Tab.", "Musica in pausa in questa scheda.", "Muziek gepauzeerd op dit tabblad.", "Музыка на паузе на этой вкладке."}},
    {S_Mic, {"Microphone", "Microfone", "Micrófono", "Microphone", "Mikrofon", "Microfono", "Microfoon", "Микрофон"}},
    {S_MicHint, {"Talk or blow near the GamePad microphone.", "Fale ou sopre perto do microfone do GamePad.", "Habla o sopla cerca del micrófono del GamePad.", "Parlez ou soufflez près du micro du GamePad.", "Sprich oder puste nah am GamePad-Mikrofon.", "Parla o soffia vicino al microfono del GamePad.", "Praat of blaas bij de GamePad-microfoon.", "Говорите или дуйте рядом с микрофоном GamePad."}},
    {S_MicOff, {"Microphone not available.", "Microfone indisponível.", "Micrófono no disponible.", "Micro indisponible.", "Mikrofon nicht verfügbar.", "Microfono non disponibile.", "Microfoon niet beschikbaar.", "Микрофон недоступен."}},
    {S_RemoteSpeaker, {"Wii Remote speaker", "Alto-falante do Wii Remote", "Altavoz del Wii Remote", "Haut-parleur Wii Remote", "Wii Remote-Lautsprecher", "Altoparlante Wii Remote", "Wii Remote-luidspreker", "Динамик Wii Remote"}},
    {S_RemoteHint1, {"Beeps from the speaker inside the Wii Remote.", "Bipa no alto-falante dentro do Wii Remote.", "Pita en el altavoz dentro del Wii Remote.", "Bip dans le haut-parleur du Wii Remote.", "Piept im Lautsprecher der Wii Remote.", "Bip dall'altoparlante del Wii Remote.", "Piept uit de luidspreker in de Wii Remote.", "Сигнал из динамика внутри Wii Remote."}},
    {S_RemoteHint2, {"No sound? Check its volume in the HOME Menu.", "Sem som? Veja o volume dele no Menu HOME.", "¿Sin sonido? Revisa su volumen en el menú HOME.", "Pas de son ? Vérifiez son volume dans le menu HOME.", "Kein Ton? Lautstärke im HOME-Menü prüfen.", "Niente suono? Controlla il volume nel menu HOME.", "Geen geluid? Controleer het volume in het HOME-menu.", "Нет звука? Проверьте громкость в меню HOME."}},
    {S_Leds, {"LEDs", "LEDs", "LED", "LED", "LEDs", "LED", "Leds", "Светодиоды"}},
    {S_LedHint, {"Tap a number to switch that LED on or off.", "Toque num número para ligar ou desligar o LED.", "Toca un número para encender o apagar ese LED.", "Touchez un chiffre pour allumer ou éteindre la LED.", "Tippe eine Zahl an, um die LED zu schalten.", "Tocca un numero per accendere o spegnere il LED.", "Tik op een nummer om die led aan of uit te zetten.", "Коснитесь цифры, чтобы включить или выключить светодиод."}},
    {S_CamStarting, {"Starting the camera...", "Ligando a câmera...", "Encendiendo la cámara...", "Démarrage de la caméra...", "Kamera wird gestartet...", "Avvio della fotocamera...", "Camera starten...", "Запуск камеры..."}},
    {S_CamFailed, {"Camera not available (error %d).", "Câmera indisponível (erro %d).", "Cámara no disponible (error %d).", "Caméra indisponible (erreur %d).", "Kamera nicht verfügbar (Fehler %d).", "Fotocamera non disponibile (errore %d).", "Camera niet beschikbaar (fout %d).", "Камера недоступна (ошибка %d)."}},
    {S_CamHint1, {"Live picture from the GamePad camera.", "Imagem ao vivo da câmera do GamePad.", "Imagen en vivo de la cámara del GamePad.", "Image en direct de la caméra du GamePad.", "Live-Bild der GamePad-Kamera.", "Immagine dal vivo della fotocamera del GamePad.", "Live beeld van de GamePad-camera.", "Изображение с камеры GamePad."}},
    {S_CamHint2, {"Look for blur, spots or dead pixels.", "Veja se há borrões, manchas ou pixels mortos.", "Busca borrones, manchas o píxeles muertos.", "Cherchez flou, taches ou pixels morts.", "Achte auf Unschärfe, Flecken, tote Pixel.", "Cerca sfocature, macchie o pixel morti.", "Let op wazigheid, vlekken of dode pixels.", "Ищите размытость, пятна, битые пиксели."}},
    {S_HoldHomeExit, {"Keep holding to exit...", "Continue segurando para sair...", "Sigue manteniendo para salir...", "Maintenez pour quitter...", "Weiter halten zum Beenden...", "Continua a tenere per uscire...", "Blijf vasthouden om te stoppen...", "Держите, чтобы выйти..."}},
    {S_ComboHint, {"D-pad Right/Left: next/previous tab", "Direcional Esq./Dir.: trocar aba", "Cruceta Izq./Der.: cambiar pestaña", "Croix Gauche/Droite : changer d'onglet", "Steuerkreuz Links/Rechts: Tab wechseln", "Croce Sin./Des.: cambia scheda", "Kruis Links/Rechts: tabblad wisselen", "Крестовина влево/вправо: вкладки"}},
    {S_Recenter, {"Recenter", "Recentralizar", "Recentrar", "Recentrer", "Zentrieren", "Ricentra", "Centreren", "Центр"}},
    {S_RecenterHint, {"Hold the controller straight and tap Recenter.", "Segure o controle reto e toque em Recentralizar.", "Sujeta el mando recto y toca Recentrar.", "Tenez la manette droite et touchez Recentrer.", "Controller gerade halten, Zentrieren antippen.", "Tieni il controller dritto e tocca Ricentra.", "Houd de controller recht en tik op Centreren.", "Держите ровно и нажмите Центр."}},
    {S_TiltOnly, {"Wii Remote: tilt only (turns need a MotionPlus).", "Wii Remote: só inclinação (giros com MotionPlus).", "Wii Remote: solo inclinación (giros con MotionPlus).", "Wii Remote : inclinaison seule (rotation : MotionPlus).", "Wii Remote: nur Neigung (Drehung mit MotionPlus).", "Wii Remote: solo inclinazione (rotazioni con MotionPlus).", "Wii Remote: alleen kantelen (draaien met MotionPlus).", "Wii Remote: только наклон (повороты с MotionPlus)."}},
    {S_NunchukTiltOnly, {"Nunchuk: tilt only, it has no gyroscope.", "Nunchuk: só inclinação, não tem giroscópio.", "Nunchuk: solo inclinación, no tiene giroscopio.", "Nunchuk : inclinaison seule, pas de gyroscope.", "Nunchuk: nur Neigung, kein Gyroskop.", "Nunchuk: solo inclinazione, niente giroscopio.", "Nunchuk: alleen kantelen, geen gyroscoop.", "Nunchuk: только наклон, гироскопа нет."}},
    {S_MainStick, {"Control Stick", "Analógico", "Stick de control", "Stick directionnel", "Control-Stick", "Stick di controllo", "Stuurstick", "Стик управления"}},
    {S_CStick, {"C-Stick", "C-Stick", "Stick C", "Stick C", "C-Stick", "Stick C", "C-stick", "C-стик"}},
    {S_FtChangeTab, {"Change tab", "Trocar aba", "Cambiar pestaña", "Changer d'onglet", "Tab wechseln", "Cambia scheda", "Tabblad wisselen", "Сменить вкладку"}},
    {S_FtHold, {"Hold", "Segure", "Mantén", "Maintenir", "Halten", "Tieni", "Houd vast", "Держите"}},
    {S_FtExit, {"for 3 s to exit", "por 3 s para sair", "3 s para salir", "3 s pour quitter", "3 s zum Beenden", "per 3 s per uscire", "3 s om te stoppen", "3 с для выхода"}},
    {S_FtHomeMenu, {"HOME Menu", "Menu HOME", "Menú HOME", "Menu HOME", "HOME-Menü", "Menu HOME", "HOME-menu", "Меню HOME"}},
    {S_SensorBar, {"Sensor bar (infrared)", "Barra de sensores (infravermelho)", "Barra de sensores (infrarrojos)", "Barre capteur (infrarouge)", "Sensorleiste (Infrarot)", "Barra sensore (infrarossi)", "Sensorbalk (infrarood)", "Сенсорная панель (ИК)"}},
    {S_SensorBarIrHint, {"Infrared: see it with a phone camera.", "Infravermelho: veja pela câmera do celular.", "Infrarrojo: mírala con la cámara del móvil.", "Infrarouge : visible avec un téléphone.", "Infrarot: mit Handykamera sichtbar.", "Infrarossi: guardala col telefono.", "Infrarood: zichtbaar met telefooncamera.", "ИК: видно через камеру телефона."}},
    {S_RumbleOff1, {"No rumble? HOME Menu > GamePad settings:", "Não vibrou? Menu HOME > Config. do GamePad:", "¿No vibra? Menú HOME > Ajustes del GamePad:", "Pas de vibration ? Menu HOME > Réglages GamePad :", "Keine Vibration? HOME-Menü > GamePad-Einst.:", "Non vibra? Menu HOME > Impostazioni GamePad:", "Geen trilling? HOME-menu > GamePad-instellingen:", "Нет вибрации? Меню HOME > Настройки GamePad:"}},
    {S_RumbleOff2, {"turn Vibration on. When off, apps can't use it.", "ligue a Vibração. Desligada, nenhum app vibra.", "activa la vibración. Si está apagada, no vibra.", "activez la vibration. Sinon, rien ne vibre.", "Vibration einschalten. Sonst vibriert nichts.", "attiva la vibrazione. Se spenta, non vibra.", "zet trillen aan. Anders trilt niets.", "включите вибрацию. Иначе она не работает."}},
    {S_Firmware, {"Firmware", "Firmware", "Firmware", "Firmware", "Firmware", "Firmware", "Firmware", "Прошивка"}},
    {S_FirmwareSlot, {"Firmware (stored)", "Firmware (gravado)", "Firmware (guardado)", "Firmware (stocké)", "Firmware (gespeichert)", "Firmware (salvato)", "Firmware (opgeslagen)", "Прошивка (записанная)"}},
    {S_Hardware, {"Board / chip", "Placa / chip", "Placa / chip", "Carte / puce", "Platine / Chip", "Scheda / chip", "Bord / chip", "Плата / чип"}},
    {S_UicFirmware, {"UIC firmware", "Firmware do UIC", "Firmware del UIC", "Firmware UIC", "UIC-Firmware", "Firmware UIC", "UIC-firmware", "Прошивка UIC"}},
    {S_MacAddress, {"MAC address", "Endereço MAC", "Dirección MAC", "Adresse MAC", "MAC-Adresse", "Indirizzo MAC", "MAC-adres", "MAC-адрес"}},
    {S_InfoNotRead, {"Not read", "Não lido", "No leído", "Non lu", "Nicht gelesen", "Non letto", "Niet gelezen", "Не прочитано"}},
    {S_BatCharging, {"Charging", "Carregando", "Cargando", "En charge", "Lädt", "In carica", "Laden", "Заряжается"}},
    {S_ChargingNoLevel, {"No level while charging", "Sem nível enquanto carrega", "Sin nivel mientras carga", "Pas de niveau en charge", "Kein Stand beim Laden", "Nessun livello in carica", "Geen niveau tijdens laden", "Уровень не виден при зарядке"}},
    {S_HomeLed, {"HOME button LED (test)", "LED do botão HOME (teste)", "LED del botón HOME (prueba)", "LED du bouton HOME (test)", "LED der HOME-Taste (Test)", "LED del tasto HOME (test)", "Led van HOME-knop (test)", "Индикатор HOME (тест)"}},
    {S_HomeLedHint, {"Two patterns to try. Tap again: off.", "Dois padrões para testar. Toque de novo: apaga.", "Dos patrones para probar. Otra vez: apaga.", "Deux motifs à essayer. Retouchez : éteint.", "Zwei Muster zum Testen. Nochmal: aus.", "Due schemi da provare. Di nuovo: spento.", "Twee patronen om te testen. Nogmaals: uit.", "Два режима для проверки. Ещё раз: выкл."}},
    {S_Mag, {"Magnetometer", "Magnetômetro", "Magnetómetro", "Magnétomètre", "Magnetometer", "Magnetometro", "Magnetometer", "Магнитометр"}},
    {S_Volume, {"Volume slider", "Controle de volume", "Control de volumen", "Curseur de volume", "Lautstärkeregler", "Cursore volume", "Volumeschuif", "Ползунок громкости"}},
    {S_VolRange, {"Range %d-%d", "Faixa %d-%d", "Rango %d-%d", "Plage %d-%d", "Bereich %d-%d", "Intervallo %d-%d", "Bereik %d-%d", "Диапазон %d-%d"}},
    {S_Headphones, {"Headphones", "Fone de ouvido", "Auriculares", "Casque", "Kopfhörer", "Cuffie", "Koptelefoon", "Наушники"}},
    {S_Plugged, {"Plugged in", "Conectado", "Conectados", "Branché", "Eingesteckt", "Collegate", "Aangesloten", "Подключены"}},
    {S_NotPlugged, {"Not plugged in", "Desconectado", "Desconectados", "Non branché", "Nicht eingesteckt", "Non collegate", "Niet aangesloten", "Не подключены"}},
    {S_ScreenTest, {"Screen test", "Teste de tela", "Prueba de pantalla", "Test d'écran", "Bildschirmtest", "Test schermo", "Schermtest", "Тест экрана"}},
    {S_ScreenTestHint, {"Full-screen colors to spot dead pixels.", "Cores na tela toda para achar pixels mortos.", "Colores a pantalla completa: busca píxeles muertos.", "Couleurs plein écran : repérez les pixels morts.", "Vollbildfarben: tote Pixel finden.", "Colori a schermo intero: trova pixel morti.", "Volledige kleuren: zoek dode pixels.", "Цвета на весь экран: ищите битые пиксели."}},
    {S_ScreenNext, {"Tap or A: next color   B: exit", "Toque ou A: próxima cor   B: sair", "Toca o A: siguiente   B: salir", "Touchez ou A : suivante   B : quitter", "Tippen oder A: weiter   B: Ende", "Tocca o A: avanti   B: esci", "Tik of A: volgende   B: stop", "Касание или A: далее   B: выход"}},
    {S_ModelPro, {"Model: Classic Pro", "Modelo: Classic Pro", "Modelo: Classic Pro", "Modèle : Classic Pro", "Modell: Classic Pro", "Modello: Classic Pro", "Model: Classic Pro", "Модель: Classic Pro"}},
    {S_ModelOriginal, {"Model: Classic", "Modelo: Classic", "Modelo: Classic", "Modèle : Classic", "Modell: Classic", "Modello: Classic", "Model: Classic", "Модель: Classic"}},
    {S_Click, {"Click", "Clique", "Clic", "Clic", "Klick", "Clic", "Klik", "Клик"}},
};
// clang-format on

constexpr int kRowCount = sizeof(kRows) / sizeof(kRows[0]);
}  // namespace

Lang langFromWiiU(uint32_t code) {
    switch (code) {
        case 2: return Lang::Fr;
        case 3: return Lang::De;
        case 4: return Lang::It;
        case 5: return Lang::Es;
        case 8: return Lang::Nl;
        case 9: return Lang::Pt;
        case 10: return Lang::Ru;
        default: return Lang::En;  // 1 = English; Japanese, Chinese and Korean need a CJK font
    }
}

void setLang(Lang lang) { g_lang = lang; }
Lang lang() { return g_lang; }

const char* tr(Str id) {
    if (id < 0 || id >= kRowCount) return "?";
    return kRows[id].text[(int)g_lang];
}

bool i18nTableOk() {
    if (kRowCount != kStrCount) return false;
    for (int i = 0; i < kRowCount; ++i)
        if (kRows[i].id != i) return false;
    return true;
}

uint32_t lookalikeGlyph(uint32_t cp) {
    switch (cp) {
        case 0x041E: return 'O';     // Cyrillic capital O looks like Latin O
        case 0x041F: return 0x043F;  // capital Pe: use the lowercase pe
        default: return cp;
    }
}
