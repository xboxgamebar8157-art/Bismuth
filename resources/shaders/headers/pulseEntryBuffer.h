#define PULSE_FLAG_IS_BASE_ONLY   (1 << 26)
#define PULSE_FLAG_IS_DETAIL_ONLY (1 << 27)
#define PULSE_FLAG_IS_HSV         (1 << 28)
#define PULSE_FLAG_IS_DYNAMIC_HSV (1 << 29)
#define PULSE_FLAG_IS_ACTIVE      (1 << 30)
#define PULSE_FLAG_GET_VALUE(F) (float((F) & 0xffff) / 65535.0f)
#define PULSE_FLAG_GET_COLOR_CHANNEL(F) (((F) >> 16) & 0x3ff)

struct PulseGroupEntry {
    uint flags;
    uint colorOrHSV;
    uint hsvSatAndVal;
};

#ifdef BISMUTH_ANDROID

UNIFORM_BUFFER(PULSE_ENTRY_BUFFER_BINDING) PulseEntryBuffer {
#ifdef GLSL
    uvec4 u_pulseEntriesPacked[1024];
#else
    glm::uvec4 u_pulseEntriesPacked[1024];
#endif
};

#else

STORAGE_BUFFER(PULSE_ENTRY_BUFFER_BINDING) PulseEntryBuffer {
    PulseGroupEntry u_pulseEntries[CPP_ONLY(0)];
};

#endif

#ifdef GLSL

vec3 applyPulseEntry(vec3 color, PulseGroupEntry entry);

PulseGroupEntry getPulseEntry(uint index) {
#ifdef BISMUTH_ANDROID
    uvec4 v = u_pulseEntriesPacked[index];
    PulseGroupEntry e;
    e.flags = v.x;
    e.colorOrHSV = v.y;
    e.hsvSatAndVal = v.z;
    return e;
#else
    return u_pulseEntries[index];
#endif
}

vec4 applyPulseEntries(vec4 colorIn, uint pulseIndex, bool isBaseColor) {
    vec3 color = colorIn.rgb;

    for (;; pulseIndex++) {
        PulseGroupEntry entry = getPulseEntry(pulseIndex);
        if (entry.flags == 0u)
            break;

        if ((entry.flags & uint(PULSE_FLAG_IS_BASE_ONLY)) != 0u && !isBaseColor)
            continue;

        if ((entry.flags & uint(PULSE_FLAG_IS_DETAIL_ONLY)) != 0u && isBaseColor)
            continue;

        color = applyPulseEntry(color, entry);
    }

    return vec4(color, colorIn.a);
}

vec3 applyPulseEntry(vec3 color, PulseGroupEntry entry) {
    float value = PULSE_FLAG_GET_VALUE(entry.flags);

    if (value <= 0.0f)
        return color;

    if ((entry.flags & uint(PULSE_FLAG_IS_HSV)) != 0u) {
        uint colorChannel = PULSE_FLAG_GET_COLOR_CHANNEL(entry.flags);

        PackedHSV packedHsv;
        packedHsv.hueAndFlags = entry.colorOrHSV;
        packedHsv.satAndVal = entry.hsvSatAndVal;

        HSVStruct hsv = readHSV(packedHsv);

        vec3 srcColor = color;
        if (colorChannel != 0u)
            srcColor = getColorChannelColor(colorChannel).rgb;

        if (value == 1.0f)
            return applyHSVStruct(hsv, vec4(srcColor, 1.0)).rgb;

        if ((entry.flags & uint(PULSE_FLAG_IS_DYNAMIC_HSV)) != 0u)
            hsv = getMultipliedHSV(hsv, value);

        vec3 dstColor = applyHSVStruct(hsv, vec4(srcColor, 1.0)).rgb;

        return mix(color, dstColor, value);
    }

    vec3 dstColor = unpackUnorm4x8(entry.colorOrHSV).rgb;

    return mix(color, dstColor, value);
}

#endif
