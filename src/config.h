/*
 * msigscout - 
 * Copyright (C) 2026 Johan Henriksson johan[a]dexar.se
 *
 * msigscout is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * msigscout is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 */

#ifndef FILE__CONFIG_H
#define FILE__CONFIG_H

#define PROGRAM_NAME  "MSigScout"






// Minimum distance in pixels to treat cursor to be above a feature
#define MIN_HIT_DIST   3

// Maxium number of bytes used by the decoders for storing info for an event.
#define MAX_DECODER_DATALEN   64


// Maximum number of channels of a capture device.
#define MAX_DEVICE_CHANNELS  64


// Default samplerate when selecting a new device
#define DEFAULT_SAMPLERATE   1000000


#define DEFAULT_DIGITAL_HEIGHT  55
#define DEFAULT_DECODER_HEIGHT   55
#define DEFAULT_ANALOG_HEIGHT   60

// Minimum height of a channel in pixels
#define MINIMUM_DIGITAL_CHANNEL_HEIGHT 45
#define MINIMUM_ANALOG_CHANNEL_HEIGHT  50
#define MINIMUM_DECODER_CHANNEL_HEIGHT  50
#define MAX_DIGITAL_CHANNEL_HEIGHT 80



// Config filename
#define CONFIG_FILENAME    "config.ini"
#define CONFIG_DIR          ".config/MSigScout"



// Size of dot used to draw a sample
#define SAMPLE_DOT_WIDTH 4


// Will divide long numbers using the specified character.
// (Comment away to not divide at all)
#define LARGE_NUMBER_DIVIDER ' '
//#define LARGE_NUMBER_DIVIDER '\''


// Enable to display cursor values next to the actual sample
//#define DISPLAY_VALUE_NEXT_TO_SAMPLE


#endif

