/* All strings are rendered from the current snapshot, in the language in use at that moment (lang.h). */
#define DASH "\xe2\x80\x94"
static const char *clutch_label(int value,int fault)
{
    static const char *const names[][LANGS-1]={
      {"Unknown","Sin estado","Unbekannt","Inconnu","Sconosciuto",
       "Onbekend","Desconhecido","Nieznany","Неизвестно"},
      {"Starting","Iniciando","Startet","Démarrage","Avvio",
       "Start","A iniciar","Uruchamianie","Запуск"},
      {"Ready","Listo","Bereit","Prêt","Pronto",
       "Gereed","Pronto","Gotowe","Готово"},
      {"Calibrating","Calibrando","Kalibriert","Calibrage","Calibrazione",
       "Kalibreert","A calibrar","Kalibracja","Калибровка"},
      {"Fault, position known","Fallo con posición conocida","Fehler, Position bekannt","Défaut, position connue","Guasto, posizione nota",
       "Fout, positie bekend","Falha, posição conhecida","Błąd, pozycja znana","Сбой, положение известно"},
      {"Fault, position unknown","Fallo sin posición","Fehler, Position unbekannt","Défaut, position inconnue","Guasto, posizione ignota",
       "Fout, positie onbekend","Falha, posição desconhecida","Błąd, pozycja nieznana","Сбой, положение неизвестно"},
      {"Unknown","Sin datos","Unbekannt","Inconnu","Sconosciuto",
       "Onbekend","Desconhecido","Nieznany","Неизвестно"},
      {"Invalid","Inválido","Ungültig","Invalide","Non valido",
       "Ongeldig","Inválido","Nieprawidłowy","Неверно"},
      {"No fault","Sin error","Kein Fehler","Aucun défaut","Nessun guasto",
       "Geen fout","Sem falha","Brak błędu","Нет ошибки"},
      {"Temporarily disabled","Desactivado temporalmente","Vorübergehend deaktiviert","Désactivé temporairement","Disattivato temporaneamente",
       "Tijdelijk uitgeschakeld","Desativado temporariamente","Tymczasowo wyłączony","Временно отключено"},
      {"Emergency mode","Emergencia","Notlauf","Mode secours","Emergenza",
       "Noodloop","Modo de emergência","Tryb awaryjny","Аварийный режим"},
      {"Disabled","Desactivado","Deaktiviert","Désactivé","Disattivato",
       "Uitgeschakeld","Desativado","Wyłączony","Отключён"},
      {"Independent control","Control autónomo","Eigenständige Regelung","Commande autonome","Controllo autonomo",
       "Zelfstandige regeling","Controlo autónomo","Sterowanie niezależne","Автономный режим"},
      {"Position error","Error de precisión","Positionsfehler","Erreur de position","Errore di posizione",
       "Positiefout","Erro de posição","Błąd pozycji","Ошибка положения"},
      {"Unknown","Sin datos","Unbekannt","Inconnu","Sconosciuto",
       "Onbekend","Desconhecido","Nieznany","Неизвестно"},
      {"Invalid","Inválido","Ungültig","Invalide","Non valido",
       "Ongeldig","Inválido","Nieprawidłowy","Неверно"}};
    int code=fault?value>>4:value&15;
    if(value<0) return DASH;
    if(code>7) code=6;
    if(fault) code+=8;
    return names[code][lang_now()-1];
}

static const char *drive_label(void)
{
    if(current.lmv==1) return T("Enabled","Activado",
                "Aktiviert","Activé","Attivo",
                "Ingeschakeld","Ativado","Włączony","Включён");
    if(current.lmv==0) return T("Disabled","Desactivado",
                "Deaktiviert","Désactivé","Disattivato",
                "Uitgeschakeld","Desativado","Wyłączony","Отключён");
    if(current.clutch>=0) return clutch_label(current.clutch,current.clutch>=16);
    return busy?T("Reading...","Consultando...",
                "Wird gelesen...","Lecture...","Lettura...",
                "Lezen...","A ler...","Odczyt...","Чтение..."):DASH;
}

enum Toggle { DO_DISABLE, DO_ENABLE, DO_CANCEL, DO_NOTHING };

/* The button follows the state of the car, not the last request. */
static enum Toggle toggle_action(void)
{
    if(check_on || (check_off && current.lmv!=0)) return DO_CANCEL;
    if(current.dsc_id && !switchable(&current)) return DO_NOTHING;
    return current.lmv==0 || (forced && current.lmv!=1) ? DO_ENABLE : DO_DISABLE;
}

static const char *toggle_label(void)
{
    switch(toggle_action()) {
    case DO_ENABLE: return T("Enable xDrive","Activar xDrive",
                "xDrive aktivieren","Activer xDrive","Attiva xDrive",
                "xDrive inschakelen","Ativar xDrive","Włącz xDrive","Включить xDrive");
    case DO_CANCEL: return T("Cancel change","Cancelar cambio",
                "Änderung abbrechen","Annuler le changement","Annulla modifica",
                "Wijziging annuleren","Cancelar alteração","Anuluj zmianę","Отменить изменение");
    case DO_NOTHING: return T("Switching: not on this car","Cambio: no en este coche",
                "Schalten: nicht bei diesem Auto","Bascule : pas sur cette voiture","Commutazione: non su questa auto",
                "Schakelen: niet op deze auto","Comutação: não neste carro","Przełączanie: nie w tym aucie","Переключение: не в этой машине");
    default: return T("Disable xDrive","Desactivar xDrive",
                "xDrive deaktivieren","Désactiver xDrive","Disattiva xDrive",
                "xDrive uitschakelen","Desativar xDrive","Wyłącz xDrive","Отключить xDrive");
    }
}

static const char *service_label(void)
{
    switch(result) {
    case CLEAR_WORKING: return T("Checking and clearing...","Verificando y borrando...",
                "Prüfen und löschen...","Vérification et effacement...","Verifica e cancellazione...",
                "Controleren en wissen...","A verificar e apagar...","Sprawdzanie i kasowanie...","Проверка и стирание...");
    case CLEAR_CHANGED: return T("Data changed. Review the list","Datos distintos. Revisa la lista",
                "Daten geändert. Liste prüfen","Données modifiées. Voir la liste","Dati cambiati. Controlla la lista",
                "Gegevens gewijzigd. Bekijk de lijst","Dados alterados. Reveja a lista","Dane zmienione. Sprawdź listę","Данные изменились. Список");
    case CLEAR_STOPPED: return T("Cancelled: check speed","Cancelado: comprobar velocidad",
                "Abgebrochen: Tempo prüfen","Annulé : vérifier la vitesse","Annullato: controlla la velocità",
                "Geannuleerd: controleer de snelheid","Cancelado: verifique a velocidade","Anulowano: sprawdź prędkość","Отменено: проверьте скорость");
    case CLEAR_FAILED: return T("Request failed","No se pudo completar",
                "Anfrage fehlgeschlagen","Échec de la demande","Richiesta non riuscita",
                "Verzoek mislukt","O pedido falhou","Żądanie nie powiodło się","Запрос не выполнен");
    case CLEAR_UNVERIFIED: return T("Unverified. Refresh the list","Sin verificar. Actualiza la lista",
                "Nicht bestätigt. Liste aktualisieren","Non vérifié. Actualiser la liste","Non verificato. Aggiorna la lista",
                "Niet bevestigd. Ververs de lijst","Não verificado. Atualize a lista","Niepotwierdzone. Odśwież listę","Не проверено. Обновите список");
    case CLEAR_DONE: return T("Clear verified","Borrado verificado",
                "Löschen bestätigt","Effacement vérifié","Cancellazione verificata",
                "Wissen bevestigd","Limpeza confirmada","Kasowanie potwierdzone","Стирание подтверждено");
    case CLEAR_REMAINING: return T("Faults remain","Quedan averías",
                "Fehler noch vorhanden","Il reste des défauts","Restano guasti",
                "Er blijven fouten","Ainda há erros","Pozostały błędy","Ошибки остались");
    case CLEAR_NO_REPORT: return T("Backup failed","No se pudo guardar la copia",
                "Sicherung fehlgeschlagen","Échec de la sauvegarde","Copia non riuscita",
                "Back-up mislukt","A cópia falhou","Kopia nie powiodła się","Копия не сохранена");
    default: return "";
    }
}

/* Whole km/h; below 10 with the tenth, because the smallest speed already stops a change. */
static const char *shown_speed(char *out,size_t size)
{
    if(speed<100) return speed_text(out,size,speed);
    snprintf(out,size,"%d",(speed+5)/10);
    return out;
}

/* bmw: for the BMW list, see lang.h. */
static int rows_for(int bmw,char out[][CICFW_ROW_MAX],int max)
{
    int n=0,i;
    char at[24];
    unsigned long id;
    const Vtg *v=&current.vtg;
    time_t now=time(NULL);
    pthread_mutex_lock(&state_lock);
    bmw_list=bmw;
#define ROW(...) do { if(n<max) snprintf(out[n++],CICFW_ROW_MAX,__VA_ARGS__); } while(0)
#define FIELD(k,label,fmt) do { if(v->valid&(1u<<(k))) { ROW("%s: " fmt,label,v->value[k]); } else { ROW("%s: " DASH,label); } } while(0)
#define FLAG(k,label) ROW("%s: %s",label,!(v->valid&(1u<<(k)))?DASH:(v->value[k]?T("Yes","Sí","Ja","Oui","Sì", "Ja","Sim","Tak","Да"):T("No","No","Nein","Non","No", "Nee","Não","Nie","Нет")))
    if(confirm_bench) {
        ROW("%s",T("Cancel","Cancelar",
                "Abbrechen","Annuler","Annulla",
                "Annuleren","Cancelar","Anuluj","Отмена"));
        if(dxc_lmv84(&current)) {
            ROW("%s",T("The DSC opens the clutch","El DSC abre el embrague",
                    "Das DSC öffnet die Kupplung","Le DSC ouvre l'embrayage","Il DSC apre la frizione",
                    "De DSC opent de koppeling","O DSC abre a embraiagem","DSC otwiera sprzęgło","DSC открывает муфту"));
            ROW("%s",T("ABS, DSC and brake warnings come on","Se encienden avisos de ABS, DSC y freno",
                    "ABS-, DSC- und Bremswarnung gehen an","Alertes ABS, DSC et freins allumées","Si accendono le spie ABS, DSC e freni",
                    "ABS-, DSC- en remwaarschuwing gaan aan","Acendem-se os avisos de ABS, DSC e travões","Zapalą się kontrolki ABS, DSC i hamulców","Загорятся лампы ABS, DSC и тормозов"));
        } else {
            ROW("%s",T("Test bench mode of the transfer case","Modo banco de pruebas de la caja",
                    "Prüfstandsmodus des Verteilergetriebes","Mode banc d'essai de la boîte de transfert","Modalità banco prova del ripartitore",
                    "Testbankmodus van de verdeelbak","Modo de banco de ensaio da caixa","Tryb hamowni skrzyni rozdzielczej","Стендовый режим раздатки"));
            ROW("%s",T("Workshop function, untested","Función de taller, sin probar",
                    "Werkstattfunktion, nicht erprobt","Fonction d'atelier, non testée","Funzione da officina, non provata",
                    "Werkplaatsfunctie, niet getest","Função de oficina, não testada","Funkcja warsztatowa, nieprzetestowana","Сервисная функция, не проверена"));
        }
        ROW("%s",T("Closed area only, never on public roads","Solo en recinto cerrado, nunca en vía pública",
                "Nur auf abgesperrtem Gelände, nie auf der Straße","Terrain fermé uniquement, jamais sur route","Solo in area chiusa, mai su strada",
                "Alleen op afgesloten terrein, nooit op de weg","Só em recinto fechado, nunca na estrada","Tylko na zamkniętym terenie, nigdy na drodze","Закрытая площадка, не дорога"));
        ROW("%s",T("Open the clutch","Abrir embrague",
                "Kupplung öffnen","Ouvrir l'embrayage","Apri la frizione",
                "Koppeling openen","Abrir a embraiagem","Otwórz sprzęgło","Открыть муфту"));
    } else if(confirm_clear) {
        ROW("%s",T("Cancel","Cancelar",
                "Abbrechen","Annuler","Annulla",
                "Annuleren","Cancelar","Anuluj","Отмена"));
        ROW("%s",T("Clear the entire DSC fault memory","Borrar todas las averías del DSC",
                "Gesamten DSC-Fehlerspeicher löschen","Effacer toute la mémoire de défauts DSC","Cancella tutta la memoria guasti DSC",
                "Het hele DSC-foutgeheugen wissen","Apagar toda a memória de erros do DSC","Skasuj całą pamięć błędów DSC","Стереть все ошибки DSC"));
        ROW("%s",T("Park vehicle and switch off engine","Vehículo parado y motor apagado",
                "Fahrzeug abstellen, Motor aus","Véhicule arrêté, moteur coupé","Veicolo fermo, motore spento",
                "Auto parkeren, motor uit","Carro parado e motor desligado","Zaparkuj i wyłącz silnik","Машина стоит, двигатель выключен"));
        ROW("%s",T("Keep ignition on","Contacto dado",
                "Zündung eingeschaltet lassen","Laisser le contact mis","Lasciare il quadro acceso",
                "Contact aan laten","Manter a ignição ligada","Zostaw włączony zapłon","Оставьте зажигание включённым"));
        ROW("%s",T("Confirm clear","Confirmar borrado",
                "Löschen bestätigen","Confirmer","Conferma",
                "Wissen bevestigen","Confirmar","Potwierdź","Подтвердить"));
    } else if(fault_page) {
        ROW("%s",T("Back","Volver",
                "Zurück","Retour","Indietro",
                "Terug","Voltar","Wstecz","Назад"));
        ROW("%s",busy?T("Reading...","Leyendo...",
                "Wird gelesen...","Lecture...","Lettura...",
                "Lezen...","A ler...","Odczyt...","Чтение..."):T("Refresh","Actualizar",
                "Aktualisieren","Actualiser","Aggiorna",
                "Verversen","Atualizar","Odśwież","Обновить"));
        if(busy || current.fault_count<=0) ROW("%s",T("Clear unavailable","Borrado no disponible",
                "Löschen nicht möglich","Effacement impossible","Non cancellabile",
                "Wissen niet mogelijk","Não é possível apagar","Kasowanie niedostępne","Стирание недоступно"));
        else if(!stopped(now)) ROW("%s",T("Zero speed required","Se requiere velocidad cero",
                "Nur im Stillstand","À l'arrêt seulement","Solo a veicolo fermo",
                "Alleen bij stilstand","Só com o carro parado","Tylko na postoju","Только на стоянке"));
        else ROW("%s",T("Clear DSC faults...","Borrar averías del DSC...",
                "DSC-Fehler löschen...","Effacer défauts DSC...","Cancella guasti DSC...",
                "DSC-fouten wissen...","Apagar erros DSC...","Kasuj błędy DSC...","Стереть ошибки DSC..."));
        if(result!=CLEAR_NONE) ROW("%s",service_label());
        else if(current.fault_count<0) ROW("DSC: " DASH);
        else ROW("DSC: %d",current.fault_count);
        if(current.fault_count>12)
            ROW("%s (%d/%d)",T("Next page","Página siguiente",
                "Nächste Seite","Page suivante","Pagina successiva",
                "Volgende pagina","Página seguinte","Następna strona","Следующая страница"),1+fault_offset/12,(current.fault_count+11)/12);
        for(i=fault_offset;i<current.fault_count && i<fault_offset+12 && i<128;i++)
            ROW("DTC %04lX   %s %02X",current.faults[i].code,T("Status","Estado",
                "Status","État","Stato",
                "Status","Estado","Stan","Статус"),current.faults[i].status);
    } else if(!details) {
        ROW("xDrive: %s",drive_label());
        if(speed<0 || now<speed_time || now-speed_time>3)
            ROW("%s: " DASH,T("Speed","Velocidad",
                "Geschwindigkeit","Vitesse","Velocità",
                "Snelheid","Velocidade","Prędkość","Скорость"));
        else ROW("%s: %s km/h",T("Speed","Velocidad",
                "Geschwindigkeit","Vitesse","Velocità",
                "Snelheid","Velocidade","Prędkość","Скорость"),shown_speed(at,sizeof at));
        ROW("%s",toggle_label());
        /* Still shown as on when it was set before, so that it can be turned off. */
        ROW("%s: %s",T("Disable at startup","Desactivar al arrancar",
                "Beim Start deaktivieren","Désactiver au démarrage","Disattiva all'avvio",
                "Uitschakelen bij start","Desativar no arranque","Wyłącz przy starcie","Отключать при запуске"),
                automatic?T("on","activado","an","actif","attivo",
                "aan","ligado","wł.","вкл."):
                !auto_allowed(&current)?T("not available","no disponible","nicht verfügbar","indisponible","non disponibile",
                "niet beschikbaar","indisponível","niedostępne","недоступно"):
                T("off","desactivado","aus","inactif","spento",
                "uit","desligado","wył.","выкл."));
        if(current.fault_count<0) ROW("%s: " DASH,T("DSC faults","Averías del DSC",
                "DSC-Fehler","Défauts DSC","Guasti DSC",
                "DSC-fouten","Erros DSC","Błędy DSC","Ошибки DSC"));
        else ROW("%s: %d",T("DSC faults","Averías del DSC",
                "DSC-Fehler","Défauts DSC","Guasti DSC",
                "DSC-fouten","Erros DSC","Błędy DSC","Ошибки DSC"),current.fault_count);
        ROW("%s",T("Transfer case","Caja de transferencia",
                "Verteilergetriebe","Boîte de transfert","Ripartitore",
                "Verdeelbak","Caixa de transferência","Skrzynia rozdzielcza","Раздаточная коробка"));
        ROW("%s: %s",T("Language","Idioma","Sprache","Langue","Lingua",
                "Taal","Idioma","Język","Язык"),bmw_list && lang_choice==LANG_RU && lang_now()!=LANG_RU?"Russian":lang_names[lang_choice%LANGS]);
        if(((check_off && current.lmv!=0) || (check_on && current.lmv!=1)) && !stopped(now)) ROW("%s",T("Waiting for zero speed","Esperando velocidad cero",
                "Warten auf Stillstand","En attente de l'arrêt","In attesa di arresto",
                "Wachten op stilstand","À espera de velocidade zero","Czekam na zatrzymanie","Ожидание остановки"));
        else if(notice==LMV_REJECTED) ROW("%s (%02X)",T("Rejected by the car","Rechazado por el coche",
                "Vom Auto abgelehnt","Refusé par la voiture","Rifiutato dall'auto",
                "Geweigerd door de auto","Recusado pelo carro","Odrzucone przez auto","Отклонено машиной"),last_nrc);
        else if(notice==LMV_UNVERIFIED) ROW("%s",T("Change not confirmed","Cambio sin confirmar",
                "Änderung nicht bestätigt","Changement non confirmé","Modifica non confermata",
                "Wijziging niet bevestigd","Alteração não confirmada","Zmiana niepotwierdzona","Изменение не подтверждено"));
        else if(notice==LMV_BUSY) ROW("%s",T("Diagnosis busy","Diagnóstico ocupado",
                "Diagnose belegt","Diagnostic occupé","Diagnosi occupata",
                "Diagnose bezet","Diagnóstico ocupado","Diagnostyka zajęta","Диагностика занята"));
        else if(notice==LMV_FAILED) ROW("%s",T("No answer from the car","El coche no responde",
                "Keine Antwort vom Auto","Pas de réponse de la voiture","Nessuna risposta dall'auto",
                "Geen antwoord van de auto","Sem resposta do carro","Brak odpowiedzi auta","Нет ответа от машины"));
        else if(notice==LMV_STOPPED) ROW("%s",T("Zero speed required","Se requiere velocidad cero",
                "Nur im Stillstand","À l'arrêt seulement","Solo a veicolo fermo",
                "Alleen bij stilstand","Só com o carro parado","Tylko na postoju","Только на стоянке"));
        if(save_error) ROW("%s",T("Save failed","Error al guardar",
                "Speichern fehlgeschlagen","Échec de l'enregistrement","Salvataggio non riuscito",
                "Bewaren mislukt","Falha ao guardar","Nie udało się zapisać","Не удалось сохранить"));
    } else {
        ROW("%s",T("Back","Volver",
                "Zurück","Retour","Indietro",
                "Terug","Voltar","Wstecz","Назад"));
        ROW("%s",busy?T("Refreshing...","Actualizando...",
                "Wird aktualisiert...","Actualisation...","Aggiornamento...",
                "Verversen...","A atualizar...","Odświeżanie...","Обновление..."):T("Refresh","Actualizar",
                "Aktualisieren","Actualiser","Aggiorna",
                "Verversen","Atualizar","Odśwież","Обновить"));
        id=current.transfer_id;
        if(!id) ROW("VTG: " DASH);
        else ROW("VTG: %s %04lX",id==0x950?"VGSG90":id==0xd60?"VGSG70":id==0x1230?"LMV_84":id==0xf1480?"LMV_01":"",id);
        if(current.dsc_id) ROW("DSC: %04lX",current.dsc_id);
        if(id==0x950 || id==0xd60 || id==0x1230) {
            ROW("%s: %s",T("Clutch","Embrague",
                "Kupplung","Embrayage","Frizione",
                "Koppeling","Embraiagem","Sprzęgło","Муфта"),clutch_label(current.clutch,0));
            ROW("%s: %s",T("Control","Control",
                "Regelung","Commande","Controllo",
                "Regeling","Controlo","Sterowanie","Управление"),clutch_label(current.clutch,1));
        }
        if(id==0x1230) {
            FIELD(TARGET,T("Requested torque","Par solicitado",
                "Sollmoment","Couple demandé","Coppia richiesta",
                "Gevraagd koppel","Binário pedido","Zadany moment","Заданный момент"),"%.0f Nm");
            FIELD(ACTUAL,T("Actual torque","Par real",
                "Istmoment","Couple réel","Coppia reale",
                "Werkelijk koppel","Binário real","Rzeczywisty moment","Фактический момент"),"%.0f Nm");
            FIELD(CURRENT,T("Actuator current","Corriente del actuador",
                "Stellerstrom","Courant actionneur","Corrente attuatore",
                "Actuatorstroom","Corrente do atuador","Prąd siłownika","Ток привода"),"%.1f A");
            FIELD(ANGLE,T("Actuator position","Posición del actuador",
                "Stellerposition","Position actionneur","Posizione attuatore",
                "Actuatorpositie","Posição do atuador","Pozycja siłownika","Положение привода"),"%.2f°");
            FIELD(VOLT_A,"KL30","%.2f V");
            FIELD(VOLT_B,"KL30g","%.2f V");
        }
        if(id==0x950 || id==0xd60 || id==0xf1480) {
            FIELD(TARGET,T("Requested torque","Par solicitado",
                "Sollmoment","Couple demandé","Coppia richiesta",
                "Gevraagd koppel","Binário pedido","Zadany moment","Заданный момент"),"%.0f Nm");
            FIELD(ACTUAL,T("Actual torque","Par real",
                "Istmoment","Couple réel","Coppia reale",
                "Werkelijk koppel","Binário real","Rzeczywisty moment","Фактический момент"),"%.0f Nm");
            if(id==0xf1480) {
                FIELD(TARGET_Q,T("Target qualifier","Calidad de consigna",
                "Qualität Sollwert","Qualité consigne","Qualità richiesta",
                "Kwaliteit doel","Qualidade do alvo","Jakość zadanej","Качество задания"),"%.0f");
                FIELD(ACTUAL_Q,T("Torque qualifier","Calidad de par",
                "Qualität Moment","Qualité couple","Qualità coppia",
                "Kwaliteit koppel","Qualidade do binário","Jakość momentu","Качество момента"),"%.0f");
                FIELD(ECU_STATE,T("ECU state","Estado de unidad",
                "Steuergerät","État calculateur","Stato centralina",
                "Status regeleenheid","Estado da unidade","Stan sterownika","Состояние блока"),"%.0f");
                FLAG(PROTECTION,T("Protection","Protección",
                "Schutz","Protection","Protezione",
                "Bescherming","Proteção","Ochrona","Защита"));
                FLAG(EMERGENCY,T("Emergency mode","Emergencia",
                "Notlauf","Mode secours","Emergenza",
                "Noodloop","Modo de emergência","Tryb awaryjny","Аварийный режим"));
                FLAG(POSITION_UNKNOWN,T("Position unknown","Posición desconocida",
                "Position unbekannt","Position inconnue","Posizione ignota",
                "Positie onbekend","Posição desconhecida","Pozycja nieznana","Положение неизвестно"));
                FIELD(CLUTCH_STAGE,T("Clutch stage","Nivel de embrague",
                "Kupplungsstufe","Niveau embrayage","Livello frizione",
                "Koppelingsniveau","Nível da embraiagem","Stopień sprzęgła","Уровень муфты"),"%.0f");
                FIELD(MOTOR_STAGE,T("Actuator stage","Nivel de actuador",
                "Stellerstufe","Niveau actionneur","Livello attuatore",
                "Actuatorniveau","Nível do atuador","Stopień siłownika","Уровень привода"),"%.0f");
            } else {
                FIELD(OIL_TEMP,T("Oil temperature","Temperatura del aceite",
                "Öltemperatur","Température d'huile","Temperatura olio",
                "Olietemperatuur","Temperatura do óleo","Temperatura oleju","Температура масла"),"%.0f °C");
                FIELD(MOTOR_TEMP,T("Actuator temperature","Temperatura del actuador",
                "Stellertemperatur","Température actionneur","Temperatura attuatore",
                "Actuatortemperatuur","Temperatura do atuador","Temperatura siłownika","Температура привода"),"%.0f °C");
                FIELD(CLUTCH_LOAD,T("Clutch thermal load","Carga térmica del embrague",
                "Thermische Last Kupplung","Charge therm. embrayage","Carico term. frizione",
                "Warmte koppeling","Carga térm. embraiagem","Obc. cieplne sprzęgła","Нагрев муфты"),"%.0f %%");
                FIELD(MOTOR_LOAD,T("Actuator thermal load","Carga térmica del actuador",
                "Thermische Last Steller","Charge therm. actionneur","Carico term. attuatore",
                "Warmte actuator","Carga térm. atuador","Obc. cieplne siłownika","Нагрев привода"),"%.0f %%");
                FIELD(CURRENT,T("Actuator current","Corriente del actuador",
                "Stellerstrom","Courant actionneur","Corrente attuatore",
                "Actuatorstroom","Corrente do atuador","Prąd siłownika","Ток привода"),"%.1f A");
                FIELD(ANGLE,T("Actuator position","Posición del actuador",
                "Stellerposition","Position actionneur","Posizione attuatore",
                "Actuatorpositie","Posição do atuador","Pozycja siłownika","Положение привода"),"%.2f°");
                FIELD(SPEED,T("VTG speed","Velocidad VTG",
                "VTG-Geschwindigkeit","Vitesse VTG","Velocità VTG",
                "VTG-snelheid","Velocidade VTG","Prędkość VTG","Скорость VTG"),"%.1f km/h");
                FIELD(RPM,T("Engine","Motor",
                "Motor","Moteur","Motore",
                "Motor","Motor","Silnik","Двигатель"),"%.0f rpm");
            }
            FIELD(VOLT_A,"KL30","%.2f V");
            FIELD(VOLT_B,id==0xf1480?"KL30B":"KL30g","%.2f V");
        }
        if(v->faults<0) ROW("%s VTG: " DASH,T("Faults","Averías",
                "Fehler","Défauts","Guasti",
                "Fouten","Erros","Błędy","Ошибки"));
        else ROW("%s VTG: %d",T("Faults","Averías",
                "Fehler","Défauts","Guasti",
                "Fouten","Erros","Błędy","Ошибки"),v->faults);
        for(i=0;i<v->stored;i++) ROW("DTC %04lX   %s %02X",v->codes[i].code,T("Status","Estado",
                "Status","État","Stato",
                "Status","Estado","Stan","Статус"),v->codes[i].status);
    }
#undef ROW
#undef FIELD
#undef FLAG
    if(bmw && lang_now()==LANG_PL) for(i=0;i<n;i++) lang_plain(out[i]);
    bmw_list=0;
    pthread_mutex_unlock(&state_lock);
    return n;
}
static int rows(void *p,char out[][CICFW_ROW_MAX],int max) { (void)p; return rows_for(0,out,max); }
