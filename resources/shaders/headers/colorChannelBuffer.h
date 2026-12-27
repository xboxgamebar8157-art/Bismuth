#define COLOR_CHANNEL_COUNT 1101

#define COLOR_CHANNEL_BG      1000
#define COLOR_CHANNEL_G1      1001
#define COLOR_CHANNEL_LINE    1002
#define COLOR_CHANNEL_3DL     1003
#define COLOR_CHANNEL_OBJ     1004
#define COLOR_CHANNEL_P1      1005
#define COLOR_CHANNEL_P2      1006
#define COLOR_CHANNEL_LBG     1007
#define COLOR_CHANNEL_G2      1009
#define COLOR_CHANNEL_BLACK   1010
#define COLOR_CHANNEL_WHITE   1011
#define COLOR_CHANNEL_LIGHTER 1012
#define COLOR_CHANNEL_MG      1013
#define COLOR_CHANNEL_MG2     1014

#ifdef BISMUTH_ANDROID

UNIFORM_BUFFER(COLOR_CHANNEL_BUFFER_BINDING) ColorChannelBuffer {
#ifdef GLSL
    uvec4 u_channelColorsPacked[(COLOR_CHANNEL_COUNT + 3) / 4];
#else
    RGBA u_channelColors[COLOR_CHANNEL_COUNT];
    RGBA _pad[3];
#endif
};

#ifdef GLSL
vec4 getColorChannelColor(uint colorChannel) {
    uint packed = u_channelColorsPacked[colorChannel >> 2u][colorChannel & 3u];
    return unpackUnorm4x8(packed);
}
#endif

#else

STORAGE_BUFFER(COLOR_CHANNEL_BUFFER_BINDING) ColorChannelBuffer {
    RGBA u_channelColors[COLOR_CHANNEL_COUNT];
};

#ifdef GLSL
vec4 getColorChannelColor(uint colorChannel) {
    return unpackUnorm4x8(u_channelColors[colorChannel]);
}
#endif

#endif
