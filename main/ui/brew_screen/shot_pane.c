#include "shot_pane.h"
#include "esp_log.h"
#include "../../de1/profile.h"
#include "../../de1/profile_content.h"
#include "../../de1/de1_machine.h"
#include "../components/view_field.h"

#include "../colors.h"

static const char *TAG = "shot_pane";
lv_obj_t *pane_shot = NULL;
