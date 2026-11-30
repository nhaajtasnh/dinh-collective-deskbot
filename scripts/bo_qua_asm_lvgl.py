# LVGL 9.2 có vài file hợp ngữ .S cho chip ARM (Helium/NEON). Trên ESP32 chúng
# vô dụng, và trình biên dịch Xtensa còn báo lỗi khi xử lý chúng (log 30/11/2026:
# lv_blend_helium.S → "unknown opcode or format name 'typedef'"). Bỏ hẳn khỏi bản build.
Import("env")


def bo_qua(node):
    return None


env.AddBuildMiddleware(bo_qua, "*lvgl*.S")
