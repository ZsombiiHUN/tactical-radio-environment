/* SPDX-License-Identifier: MIT
 *
 * Manpack plugin API, version 1.
 *
 * A plugin is a 64-bit DLL in Manpack's plugin folder that exports manpack_plugin(). Manpack calls it
 * once, and then uses the callbacks in the ManpackPlugin it returns. Any callback may be NULL.
 *
 * Threads
 *   - init, shutdown and all on_* event callbacks run on one plugin thread, one at a time.
 *   - The audio callbacks run on Manpack's audio thread, one at a time, but possibly at the same time as
 *     an event callback. Keep them fast: a block is 10 ms, and all plugins share that time.
 *   - Host functions may be called from any thread, also from inside callbacks, from the moment
 *     manpack_plugin() is called until shutdown returns.
 *   - No callback runs once shutdown has been called.
 *
 * Conventions
 *   - Strings are UTF-8. Client and channel IDs are never 0.
 *   - Audio is signed 16-bit, 48 kHz, interleaved, in blocks of MANPACK_FRAME samples per channel.
 *   - Functions that fill a buffer return the size they needed. A larger result than the given capacity
 *     means that it did not fit; strings are then cut off, but always terminated.
 *   - Later versions only add members at the end of the structs. Check host->size before using a member
 *     that is newer than version 1.
 */
#ifndef MANPACK_PLUGIN_H
#define MANPACK_PLUGIN_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define MANPACK_API_VERSION 1
#define MANPACK_SAMPLE_RATE 48000
#define MANPACK_FRAME 480
#define MANPACK_MAX_CLIENT_DATA 4096 /* bytes, without the terminator */
#define MANPACK_MAX_MESSAGE 8192     /* bytes */

#ifdef _WIN32
#define MANPACK_CALL __cdecl
#define MANPACK_EXPORT __declspec(dllexport)
#else
#define MANPACK_CALL
#define MANPACK_EXPORT __attribute__((visibility("default")))
#endif

typedef uint32_t ManpackClientId;
typedef uint32_t ManpackChannelId;

/* log levels */
#define MANPACK_LOG_INFO 0
#define MANPACK_LOG_WARNING 1 /* also shown to the user */
#define MANPACK_LOG_ERROR 2   /* also shown to the user */

/* get_client_int */
#define MANPACK_CLIENT_CHANNEL 1   /* channel ID */
#define MANPACK_CLIENT_TALKING 2   /* 1 while the client transmits */
#define MANPACK_CLIENT_MIC_MUTED 3
#define MANPACK_CLIENT_DEAFENED 4
#define MANPACK_CLIENT_MUTED_BY_PLUGIN 5 /* by this plugin's set_clients_muted */

/* get_client_string */
#define MANPACK_CLIENT_NAME 1
#define MANPACK_CLIENT_UID 2 /* the same user has the same UID on every server */

/* get_server_string */
#define MANPACK_SERVER_NAME 1
#define MANPACK_SERVER_UID 2 /* stays the same as long as the server keeps its certificate */

/* get_channel_int */
#define MANPACK_CHANNEL_BITRATE 1 /* Opus bits per second */
#define MANPACK_CHANNEL_HAS_PASSWORD 2
#define MANPACK_CHANNEL_PARENT 3      /* ID of the channel this one is in, 0 at the top level */
#define MANPACK_CHANNEL_MAX_CLIENTS 4 /* 0 for no limit */
#define MANPACK_CHANNEL_TEMPORARY 5   /* made by a user, goes away when empty */

/* get_channel_string */
#define MANPACK_CHANNEL_NAME 1
#define MANPACK_CHANNEL_TOPIC 2

/* get_local_int */
#define MANPACK_LOCAL_VOICE_ACTIVATION 1 /* 1: voice activation or always on, 0: push-to-talk */
#define MANPACK_LOCAL_USER_MIC_MUTED 2   /* muted by the user, not by a plugin */
#define MANPACK_LOCAL_DEAFENED 3
/* 1 while the user transmits by their own push-to-talk or voice activation, so not because of set_mic_open alone */
#define MANPACK_LOCAL_USER_TALKING 4

typedef struct ManpackHost {
    uint32_t size;        /* of this struct in the running Manpack */
    uint32_t api_version; /* of the running Manpack */
    void *context;        /* Manpack's own */

    void(MANPACK_CALL *log)(const struct ManpackHost *host, int32_t level, const char *text);
    /* A folder for the plugin's settings. It exists. */
    size_t(MANPACK_CALL *get_data_folder)(const struct ManpackHost *host, char *buffer, size_t capacity);

    /* 0 while not connected */
    ManpackClientId(MANPACK_CALL *get_own_client)(const struct ManpackHost *host);
    /* Clients in a channel, or on the whole server if channel is 0. Includes this one. Returns how many there are. */
    size_t(MANPACK_CALL *get_clients)(const struct ManpackHost *host, ManpackChannelId channel, ManpackClientId *ids, size_t capacity);
    /* -1 if there is no such client or field */
    int32_t(MANPACK_CALL *get_client_int)(const struct ManpackHost *host, ManpackClientId client, int32_t field);
    /* Returns bytes needed with the terminator, or 0 if there is no such client or field. */
    size_t(MANPACK_CALL *get_client_string)(const struct ManpackHost *host, ManpackClientId client, int32_t field, char *buffer, size_t capacity);
    size_t(MANPACK_CALL *get_server_string)(const struct ManpackHost *host, int32_t field, char *buffer, size_t capacity);

    size_t(MANPACK_CALL *get_channels)(const struct ManpackHost *host, ManpackChannelId *ids, size_t capacity);
    int32_t(MANPACK_CALL *get_channel_int)(const struct ManpackHost *host, ManpackChannelId channel, int32_t field);
    size_t(MANPACK_CALL *get_channel_string)(const struct ManpackHost *host, ManpackChannelId channel, int32_t field, char *buffer, size_t capacity);
    /* Asks the server to move this client. password may be NULL. on_client_moved follows if it worked. */
    void(MANPACK_CALL *join_channel)(const struct ManpackHost *host, ManpackChannelId channel, const char *password);

    /* What the same plugin published on that client; 0 if nothing. */
    size_t(MANPACK_CALL *get_client_data)(const struct ManpackHost *host, ManpackClientId client, char *buffer, size_t capacity);
    /* Publishes a string about this client to the same plugin on every client, also to those who connect later.
     * Remembered over reconnects. Returns 0 if it is too long. */
    int32_t(MANPACK_CALL *set_own_data)(const struct ManpackHost *host, const char *text);
    /* Sends bytes to the same plugin on other clients in this channel: to all if ids is NULL. Reliable and in order.
     * The server fills in the sender. Returns 0 if not connected or too long. */
    int32_t(MANPACK_CALL *send_message)(const struct ManpackHost *host, const ManpackClientId *ids, size_t count, const void *data, size_t length);

    /* Voices this plugin does not want. The server stops sending them. All are unmuted when the connection ends. */
    void(MANPACK_CALL *set_clients_muted)(const struct ManpackHost *host, const ManpackClientId *ids, size_t count, int32_t muted);
    /* Holds the microphone closed, whatever the user does. */
    void(MANPACK_CALL *set_mic_blocked)(const struct ManpackHost *host, int32_t blocked);
    /* Holds the microphone open like push-to-talk, unless the user muted it or a plugin blocks it. */
    void(MANPACK_CALL *set_mic_open)(const struct ManpackHost *host, int32_t open);
    int32_t(MANPACK_CALL *get_local_int)(const struct ManpackHost *host, int32_t field);

    /* Mixes a sound into this user's output only. Any rate from 8 to 192 kHz, 1 or 2 channels. It is copied. */
    int32_t(MANPACK_CALL *play_sound)(const struct ManpackHost *host, const int16_t *samples, size_t frames, uint32_t channels, uint32_t sample_rate, float gain);

    /* Tells Manpack that the player is in the game, so that it stays quiet about people who come and go. */
    void(MANPACK_CALL *set_in_game)(const struct ManpackHost *host, int32_t in_game);
} ManpackHost;

typedef struct ManpackPlugin {
    uint32_t size;        /* sizeof(ManpackPlugin) */
    uint32_t api_version; /* MANPACK_API_VERSION */

    /* Lower-case letters, digits, '-' and '_', at most 32. Players' plugins find each other by this. */
    const char *id;
    const char *name;
    const char *version;
    const char *author;
    /* Channels on_voice_audio wants: 1 or 2 */
    uint32_t voice_channels;

    /* Return 1 on success; 0 unloads the plugin without calling shutdown. on_connected follows if already connected. */
    int32_t(MANPACK_CALL *init)(void);
    void(MANPACK_CALL *shutdown)(void);

    void(MANPACK_CALL *on_connected)(ManpackClientId own_client);
    void(MANPACK_CALL *on_disconnected)(void);
    void(MANPACK_CALL *on_client_joined)(ManpackClientId client);
    void(MANPACK_CALL *on_client_left)(ManpackClientId client);
    /* Also for this client itself */
    void(MANPACK_CALL *on_client_moved)(ManpackClientId client, ManpackChannelId from, ManpackChannelId to);
    /* Also for this client itself */
    void(MANPACK_CALL *on_talking)(ManpackClientId client, int32_t talking);
    void(MANPACK_CALL *on_client_data)(ManpackClientId client);
    void(MANPACK_CALL *on_message)(ManpackClientId from, const void *data, size_t length);

    /* The microphone, mono. *transmit is 1 if this block will be sent. The samples may be changed, and *transmit
     * may be cleared. */
    void(MANPACK_CALL *on_mic_audio)(int16_t *samples, size_t frames, int32_t *transmit);
    /* One client's voice before mixing, with voice_channels channels. Only called while that client is heard. */
    void(MANPACK_CALL *on_voice_audio)(ManpackClientId client, int16_t *samples, size_t frames, uint32_t channels);
    /* Everything mixed together, right before the speakers. Called for every block while connected, also in silence.
     * speaker_mask has one WAVEFORMATEXTENSIBLE SPEAKER_ bit per channel, in channel order. */
    void(MANPACK_CALL *on_mix_audio)(int16_t *samples, size_t frames, uint32_t channels, uint32_t speaker_mask);
} ManpackPlugin;

/* The one function a plugin must export. host stays valid until shutdown returns. Do nothing here but fill in and
 * return the struct, which must stay valid as well; start work in init. */
MANPACK_EXPORT const ManpackPlugin *MANPACK_CALL manpack_plugin(const ManpackHost *host);

#ifdef __cplusplus
}
#endif

#endif
