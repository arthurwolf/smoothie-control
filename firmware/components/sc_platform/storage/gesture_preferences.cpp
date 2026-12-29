#include "sc_platform/gesture_preferences.hpp"
#include <algorithm>
#include <set>
namespace smoothie_control::platform {
namespace {
const char* record_key(ControlScheme scheme){
    switch(scheme){
        case ControlScheme::none:return "gestures_none";
        case ControlScheme::encoder:return "gestures_wheel";
        case ControlScheme::cross:return "gestures_cross";
        case ControlScheme::two_button:return "gestures_two";
    }
    return nullptr;
}
Status decode(const Bytes& document,GestureConfiguration& out){
    Limits limits;limits.max_document_bytes=16384;
    auto value=read_restricted_yaml(document,limits);
    if(!value.ok)return Status::failure("gesture_settings_invalid",value.error.message);
    auto decoded=decode_gesture_configuration(value.value);
    if(!decoded.ok)return Status::failure(decoded.error.code,decoded.error.message);
    out=std::move(decoded.value);return {};
}
}
Status GesturePreferences::read(ControlScheme scheme,GestureConfiguration& out,bool has_back){
    const auto key=record_key(scheme);if(!key)return Status::failure("gesture_scheme","Unknown control scheme");
    Bytes document;auto status=settings_.read(key,document);
    if(status.code=="settings_not_found"){
        GestureConfiguration defaults;
        if(scheme!=ControlScheme::none)defaults.bindings=default_gesture_bindings(scheme!=ControlScheme::two_button&&has_back);
        out=std::move(defaults);return {};
    }
    return status.ok()?decode(document,out):status;
}
Status GesturePreferences::write(ControlScheme scheme,const Bytes& document){
    const auto key=record_key(scheme);if(!key)return Status::failure("gesture_scheme","Unknown control scheme");
    GestureConfiguration parsed;auto valid=decode(document,parsed);if(!valid.ok())return valid;
    Bytes previous;auto status=settings_.read(key,previous);
    if(status.ok()){valid=decode(previous,parsed);if(!valid.ok())return valid;}
    else if(status.code!="settings_not_found")return status;
    // Settings owns the envelope checksum, commit and authoritative readback.
    return settings_.write(key,document);
}
Status GesturePreferences::write(ControlScheme scheme,const GestureConfiguration& configuration){
    auto encoded=encode_gesture_configuration(configuration);
    return encoded.ok?write(scheme,encoded.value):Status::failure(encoded.error.code,encoded.error.message);
}
Status GesturePreferences::write_favorites(const FavoriteConfiguration& configuration){
    auto encoded=encode_favorite_configuration(configuration);
    return encoded.ok?write_favorites(encoded.value):Status::failure(encoded.error.code,encoded.error.message);
}
Status GesturePreferences::read_favorites(FavoriteConfiguration& out){
    Bytes document;auto status=settings_.read("favorites_v1",document);
    if(status.code=="settings_not_found"){out=FavoriteConfiguration{};return {};}
    if(!status.ok())return status;
    Limits limits;limits.max_document_bytes=16384;auto value=read_restricted_yaml(document,limits);
    if(!value.ok)return Status::failure("favorites_invalid",value.error.message);
    auto decoded=decode_favorite_configuration(value.value);if(!decoded.ok)return Status::failure(decoded.error.code,decoded.error.message);
    out=std::move(decoded.value);return {};
}
Status GesturePreferences::write_favorites(const Bytes& document){
    Limits limits;limits.max_document_bytes=16384;auto value=read_restricted_yaml(document,limits);
    if(!value.ok)return Status::failure("favorites_invalid",value.error.message);
    const auto parsed=decode_favorite_configuration(value.value);if(!parsed.ok)return Status::failure(parsed.error.code,parsed.error.message);
    FavoriteConfiguration previous;const auto status=read_favorites(previous);if(!status.ok())return status;
    return settings_.write("favorites_v1",document);
}
}
