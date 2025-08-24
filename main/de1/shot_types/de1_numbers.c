#include "de1_numbers.h"
#include <math.h>
#include "esp_log.h"

static char *TAG = "de1_numbers";

double decode817(uint8_t v)
{
    ESP_LOGI(TAG, "In decode817");
    double ret = v;
    uint8_t high_bit = v & 0x80;
    if (high_bit == 0)
    {
        ret /= 10.0;
    }
    else
    {
        ret = v & 0x7f;
    }
    return ret;
}

// convert v_double to v817 format and return it in *v_817
esp_err_t encode817(double v_double, uint8_t *v_817)
{
    if (v_double >= 127.5)
    {
        return ESP_ERR_INVALID_ARG;
    }
    if (v_double > 12.75)
    {
        *v_817 = ((uint8_t)round(v_double)) | 0x80;
    }
    else
    {
        *v_817 = (uint8_t)round(v_double * 10.0);
    }
    return ESP_OK;
}

// pub fn decode817(v: u8) -> f64 {
//     let hight_bit = v & 0x80;
//     if hight_bit == 0 {
//         v as f64 / 10.0
//     } else {
//         (v & 0x7f) as f64
//     }
// }

// pub fn encode817(v: f64) -> Result<u8, Error> {
//     let mut v1 = v;
//     if v >= 127.5 {
//         return Err(Error::new(
//             ErrorKind::De1Error,
//             ErrorId::DE0009,
//             Some(format!("failed trying to convert {}", v)),
//         ));
//     }
//     if v > 12.75 {
//         v1 = v1.round();
//         Ok(v1 as u8 | 0x80)
//     } else {
//         Ok((v1 * 10.0).round() as u8)
//     }
// }
