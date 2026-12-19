fn main() {
    cc::Build::new()
        .include("lonoc")
        .file("lonoc/lonoc.c")
        .file("lonoc/lonoc_group.c")
        .file("lonoc/lonoc_sound.c")
        .std("c11")
        .warnings(true)
        .extra_warnings(true)
        .compile("lonoc");

    cc::Build::new()
        .file("lonoc/miniaudio/miniaudio.c")
        .warnings(false)
        .compile("miniaudio");

    let target_os = std::env::var("CARGO_CFG_TARGET_OS").unwrap_or_default();
    match target_os.as_str() {
        "linux" => {
            println!("cargo::rustc-link-lib=m");
            println!("cargo::rustc-link-lib=pthread");
            println!("cargo::rustc-link-lib=dl");
        }
        "macos" => {
            println!("cargo::rustc-link-lib=framework=CoreFoundation");
            println!("cargo::rustc-link-lib=framework=CoreAudio");
            println!("cargo::rustc-link-lib=framework=AudioToolbox");
        }
        "windows" => {
            println!("cargo::rustc-link-lib=ole32");
            println!("cargo::rustc-link-lib=user32");
            println!("cargo::rustc-link-lib=advapi32");
        }
        _ => {}
    }

    for path in [
        "lonoc/lonoc.h",
        "lonoc/lonoc_internal.h",
        "lonoc/lonoc.c",
        "lonoc/lonoc_group.c",
        "lonoc/lonoc_sound.c",
        "lonoc/miniaudio/miniaudio.c",
        "lonoc/miniaudio/miniaudio.h",
    ] {
        println!("cargo::rerun-if-changed={path}");
    }
}
