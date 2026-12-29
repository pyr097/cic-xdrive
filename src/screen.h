/* All strings are rendered from the current snapshot, in the language in use at that moment (lang.h). */
#define DASH "\xe2\x80\x94"
static const char *clutch_label(int value,int fault)
{
    static const char *const names[][LANGS-1]={
      {"Unknown","Sin estado","Unbekannt","Inconnu","Sconosciuto"},
      {"Starting","Iniciando","Startet","Démarrage","Avvio"},
      {"Ready","Listo","Bereit","Prêt","Pronto"},
      {"Calibrating","Calibrando","Kalibriert","Calibrage","Calibrazione"},
      {"Fault, position known","Fallo con posición conocida","Fehler, Position bekannt","Défaut, position connue","Guasto, posizione nota"},
      {"Fault, position unknown","Fallo sin posición","Fehler, Position unbekannt","Défaut, position inconnue","Guasto, posizione ignota"},
      {"Unknown","Sin datos","Unbekannt","Inconnu","Sconosciuto"},
      {"Invalid","Inválido","Ungültig","Invalide","Non valido"},
      {"No fault","Sin error","Kein Fehler","Aucun défaut","Nessun guasto"},
      {"Temporarily disabled","Desactivado temporalmente","Vorübergehend deaktiviert","Désactivé temporairement","Disattivato temporaneamente"},
      {"Emergency mode","Emergencia","Notlauf","Mode secours","Emergenza"},
      {"Disabled","Desactivado","Deaktiviert","Désactivé","Disattivato"},
      {"Independent control","Control autónomo","Eigenständige Regelung","Commande autonome","Controllo autonomo"},
      {"Position error","Error de precisión","Positionsfehler","Erreur de position","Errore di posizione"},
      {"Unknown","Sin datos","Unbekannt","Inconnu","Sconosciuto"},
      {"Invalid","Inválido","Ungültig","Invalide","Non valido"}};
    int code=fault?value>>4:value&15;
    if(value<0) return DASH;
    if(code>7) code=6;
    if(fault) code+=8;
    return names[code][lang_now()-1];
}

static const char *drive_label(void)
{
    if(current.lmv==1) return T("Enabled","Activado",
                "Aktiviert","Activé","Attivo");
    if(current.lmv==0) return T("Disabled","Desactivado",
                "Deaktiviert","Désactivé","Disattivato");
    if(current.clutch>=0) return clutch_label(current.clutch,current.clutch>=16);
    return busy?T("Reading...","Consultando...",
                "Wird gelesen...","Lecture...","Lettura..."):DASH;
}

static const char *service_label(void)
{
    switch(result) {
    case CLEAR_WORKING: return T("Checking and clearing...","Verificando y borrando...",
                "Prüfen und löschen...","Vérification et effacement...","Verifica e cancellazione...");
    case CLEAR_CHANGED: return T("Data changed. Review the list","Datos distintos. Revisa la lista",
                "Daten geändert. Liste prüfen","Données modifiées. Voir la liste","Dati cambiati. Controlla la lista");
    case CLEAR_STOPPED: return T("Cancelled: check speed","Cancelado: comprobar velocidad",
                "Abgebrochen: Tempo prüfen","Annulé : vérifier la vitesse","Annullato: controlla la velocità");
    case CLEAR_FAILED: return T("Request failed","No se pudo completar",
                "Anfrage fehlgeschlagen","Échec de la demande","Richiesta non riuscita");
    case CLEAR_UNVERIFIED: return T("Unverified. Refresh the list","Sin verificar. Actualiza la lista",
                "Nicht bestätigt. Liste aktualisieren","Non vérifié. Actualiser la liste","Non verificato. Aggiorna la lista");
    case CLEAR_DONE: return T("Clear verified","Borrado verificado",
                "Löschen bestätigt","Effacement vérifié","Cancellazione verificata");
    case CLEAR_REMAINING: return T("Faults remain","Quedan averías",
                "Fehler noch vorhanden","Il reste des défauts","Restano guasti");
    case CLEAR_NO_REPORT: return T("Backup failed","No se pudo guardar la copia",
                "Sicherung fehlgeschlagen","Échec de la sauvegarde","Copia non riuscita");
    default: return "";
    }
}

/* The car was identified, but its controllers are not ones that can be switched (F10/F11 and others). */
static int no_switch(void)
{
    return current.dsc_id && !lmv_supported(&current) && !dxc_supported(&current);
}

static int rows(void *p,char out[][CICFW_ROW_MAX],int max)
{
    int n=0,i;
    unsigned long id;
    const Vtg *v=&current.vtg;
    time_t now=time(NULL);
    (void)p;
    pthread_mutex_lock(&state_lock);
#define ROW(...) do { if(n<max) snprintf(out[n++],CICFW_ROW_MAX,__VA_ARGS__); } while(0)
#define FIELD(k,label,fmt) do { if(v->valid&(1u<<(k))) { ROW("%s: " fmt,label,v->value[k]); } else { ROW("%s: " DASH,label); } } while(0)
#define FLAG(k,label) ROW("%s: %s",label,!(v->valid&(1u<<(k)))?DASH:(v->value[k]?T("Yes","Sí","Ja","Oui","Sì"):T("No","No","Nein","Non","No")))
    if(confirm_clear) {
        ROW("%s",T("Cancel","Cancelar",
                "Abbrechen","Annuler","Annulla"));
        ROW("%s",T("Clear the entire DSC fault memory","Borrar todas las averías del DSC",
                "Gesamten DSC-Fehlerspeicher löschen","Effacer toute la mémoire de défauts DSC","Cancella tutta la memoria guasti DSC"));
        ROW("%s",T("Park vehicle and switch off engine","Vehículo parado y motor apagado",
                "Fahrzeug abstellen, Motor aus","Véhicule arrêté, moteur coupé","Veicolo fermo, motore spento"));
        ROW("%s",T("Keep ignition on","Contacto dado",
                "Zündung eingeschaltet lassen","Laisser le contact mis","Lasciare il quadro acceso"));
        ROW("%s",T("Confirm clear","Confirmar borrado",
                "Löschen bestätigen","Confirmer","Conferma"));
    } else if(fault_page) {
        ROW("%s",T("Back","Volver",
                "Zurück","Retour","Indietro"));
        ROW("%s",busy?T("Reading...","Leyendo...",
                "Wird gelesen...","Lecture...","Lettura..."):T("Refresh","Actualizar",
                "Aktualisieren","Actualiser","Aggiorna"));
        if(busy || current.fault_count<=0) ROW("%s",T("Clear unavailable","Borrado no disponible",
                "Löschen nicht möglich","Effacement impossible","Non cancellabile"));
        else if(!stopped(now)) ROW("%s",T("Zero speed required","Se requiere velocidad cero",
                "Nur im Stillstand","À l'arrêt seulement","Solo a veicolo fermo"));
        else ROW("%s",T("Clear DSC faults...","Borrar averías del DSC...",
                "DSC-Fehler löschen...","Effacer défauts DSC...","Cancella guasti DSC..."));
        if(result!=CLEAR_NONE) ROW("%s",service_label());
        else if(current.fault_count<0) ROW("DSC: " DASH);
        else ROW("DSC: %d",current.fault_count);
        if(current.fault_count>12)
            ROW("%s (%d/%d)",T("Next page","Página siguiente",
                "Nächste Seite","Page suivante","Pagina successiva"),1+fault_offset/12,(current.fault_count+11)/12);
        for(i=fault_offset;i<current.fault_count && i<fault_offset+12 && i<128;i++)
            ROW("DTC %04lX   %s %02X",current.faults[i].code,T("Status","Estado",
                "Status","État","Stato"),current.faults[i].status);
    } else if(!details) {
        ROW("xDrive: %s",drive_label());
        if(speed<0 || now<speed_time || now-speed_time>3)
            ROW("%s: " DASH,T("Speed","Velocidad",
                "Geschwindigkeit","Vitesse","Velocità"));
        else ROW("%s: %d",T("Speed","Velocidad",
                "Geschwindigkeit","Vitesse","Velocità"),speed);
        if(no_switch()) ROW("%s",T("Switching: not on this car","Cambio: no en este coche",
                "Schalten: nicht bei diesem Auto","Bascule : pas sur cette voiture","Commutazione: non su questa auto"));
        else ROW("%s",(check_off || current.lmv==0)?T("Enable xDrive","Activar xDrive",
                "xDrive aktivieren","Activer xDrive","Attiva xDrive"):T("Disable xDrive","Desactivar xDrive",
                "xDrive deaktivieren","Désactiver xDrive","Disattiva xDrive"));
        /* Still shown as on when it was set before, so that it can be turned off. */
        ROW("%s: %s",T("Disable at startup","Desactivar al arrancar",
                "Beim Start deaktivieren","Désactiver au démarrage","Disattiva all'avvio"),
                automatic?T("on","activado","an","actif","attivo"):
                no_switch()?T("not available","no disponible","nicht verfügbar","indisponible","non disponibile"):
                T("off","desactivado","aus","inactif","spento"));
        if(current.fault_count<0) ROW("%s: " DASH,T("Faults","Averías",
                "Fehler","Défauts","Guasti"));
        else ROW("%s: %d",T("Faults","Averías",
                "Fehler","Défauts","Guasti"),current.fault_count);
        ROW("%s",T("VTG details","Datos VTG",
                "VTG-Daten","Données VTG","Dati VTG"));
        ROW("%s: %s",T("Language","Idioma","Sprache","Langue","Lingua"),lang_names[lang_choice%LANGS]);
        if((check_off || check_on) && !no_switch() && !stopped(now)) ROW("%s",T("Waiting for zero speed","Esperando velocidad cero",
                "Warten auf Stillstand","En attente de l'arrêt","In attesa di arresto"));
        if(save_error) ROW("%s",T("Save failed","Error al guardar",
                "Speichern fehlgeschlagen","Échec de l'enregistrement","Salvataggio non riuscito"));
    } else {
        ROW("%s",T("Back","Volver",
                "Zurück","Retour","Indietro"));
        ROW("%s",busy?T("Refreshing...","Actualizando...",
                "Wird aktualisiert...","Actualisation...","Aggiornamento..."):T("Refresh","Actualizar",
                "Aktualisieren","Actualiser","Aggiorna"));
        id=current.transfer_id;
        if(!id) ROW("VTG: " DASH);
        else ROW("VTG: %s %04lX",id==0x950?"VGSG90":id==0xd60?"VGSG70":id==0x1230?"LMV_84":id==0xf1480?"LMV_01":"",id);
        if(current.dsc_id) ROW("DSC: %04lX",current.dsc_id);
        if(id==0x950 || id==0xd60 || id==0x1230) {
            ROW("%s: %s",T("Clutch","Embrague",
                "Kupplung","Embrayage","Frizione"),clutch_label(current.clutch,0));
            ROW("%s: %s",T("Control","Control",
                "Regelung","Commande","Controllo"),clutch_label(current.clutch,1));
        }
        if(id==0x1230) {
            FIELD(TARGET,T("Requested torque","Par solicitado",
                "Sollmoment","Couple demandé","Coppia richiesta"),"%.0f Nm");
            FIELD(ACTUAL,T("Actual torque","Par real",
                "Istmoment","Couple réel","Coppia reale"),"%.0f Nm");
        }
        if(id==0x950 || id==0xd60 || id==0xf1480) {
            FIELD(TARGET,T("Requested torque","Par solicitado",
                "Sollmoment","Couple demandé","Coppia richiesta"),"%.0f Nm");
            FIELD(ACTUAL,T("Actual torque","Par real",
                "Istmoment","Couple réel","Coppia reale"),"%.0f Nm");
            if(id==0xf1480) {
                FIELD(TARGET_Q,T("Target qualifier","Calidad de consigna",
                "Qualität Sollwert","Qualité consigne","Qualità richiesta"),"%.0f");
                FIELD(ACTUAL_Q,T("Torque qualifier","Calidad de par",
                "Qualität Moment","Qualité couple","Qualità coppia"),"%.0f");
                FIELD(ECU_STATE,T("ECU state","Estado de unidad",
                "Steuergerät","État calculateur","Stato centralina"),"%.0f");
                FLAG(PROTECTION,T("Protection","Protección",
                "Schutz","Protection","Protezione"));
                FLAG(EMERGENCY,T("Emergency mode","Emergencia",
                "Notlauf","Mode secours","Emergenza"));
                FLAG(POSITION_UNKNOWN,T("Position unknown","Posición desconocida",
                "Position unbekannt","Position inconnue","Posizione ignota"));
                FIELD(CLUTCH_STAGE,T("Clutch stage","Nivel de embrague",
                "Kupplungsstufe","Niveau embrayage","Livello frizione"),"%.0f");
                FIELD(MOTOR_STAGE,T("Actuator stage","Nivel de actuador",
                "Stellerstufe","Niveau actionneur","Livello attuatore"),"%.0f");
            } else {
                FIELD(OIL_TEMP,T("Oil temperature","Temperatura del aceite",
                "Öltemperatur","Température d'huile","Temperatura olio"),"%.0f °C");
                FIELD(MOTOR_TEMP,T("Actuator temperature","Temperatura del actuador",
                "Stellertemperatur","Température actionneur","Temperatura attuatore"),"%.0f °C");
                FIELD(CLUTCH_LOAD,T("Clutch thermal load","Carga térmica del embrague",
                "Thermische Last Kupplung","Charge therm. embrayage","Carico term. frizione"),"%.0f %%");
                FIELD(MOTOR_LOAD,T("Actuator thermal load","Carga térmica del actuador",
                "Thermische Last Steller","Charge therm. actionneur","Carico term. attuatore"),"%.0f %%");
                FIELD(CURRENT,T("Actuator current","Corriente del actuador",
                "Stellerstrom","Courant actionneur","Corrente attuatore"),"%.1f A");
                FIELD(ANGLE,T("Actuator position","Posición del actuador",
                "Stellerposition","Position actionneur","Posizione attuatore"),"%.2f°");
                FIELD(SPEED,T("VTG speed","Velocidad VTG",
                "VTG-Geschwindigkeit","Vitesse VTG","Velocità VTG"),"%.1f km/h");
                FIELD(RPM,T("Engine","Motor",
                "Motor","Moteur","Motore"),"%.0f rpm");
            }
            FIELD(VOLT_A,"KL30","%.2f V");
            FIELD(VOLT_B,id==0xf1480?"KL30B":"KL30g","%.2f V");
        }
        if(v->faults<0) ROW("%s VTG: " DASH,T("Faults","Averías",
                "Fehler","Défauts","Guasti"));
        else ROW("%s VTG: %d",T("Faults","Averías",
                "Fehler","Défauts","Guasti"),v->faults);
        for(i=0;i<v->stored;i++) ROW("DTC %04lX   %s %02X",v->codes[i].code,T("Status","Estado",
                "Status","État","Stato"),v->codes[i].status);
    }
#undef ROW
#undef FIELD
#undef FLAG
    pthread_mutex_unlock(&state_lock);
    return n;
}
