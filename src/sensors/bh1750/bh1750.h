//
// Created by viciu on 3/22/24.
//

#ifndef NAMF_BH1750_H
#define NAMF_BH1750_H

#include <Arduino.h>
#include "system/scheduler.h"
#include "helpers.h"
#include "html-content.h"
#include "nam_webserver.h"
#include <BH1750.h> //library header; angle brackets so case-insensitive FS does not pick this file

namespace BH17 {
    extern const char KEY[] PROGMEM;

    JsonDocument parseHTTPRequest();

    void readConfigJSON(JsonDocument);

    unsigned long process(SimpleScheduler::LoopEventType);

    String getConfigJSON();
    bool getDisplaySetting();
    void display(byte, byte, String []);

    void resultsAsHTML(String &);
    void results(String &);
    void afterSend(bool);

}


#endif //NAMF_BH1750_H
