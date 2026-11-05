@echo off
set "BIN=%VULKAN_SDK%\bin\slangc.exe"
if not exist "%BIN%" set "BIN=C:\VulkanSDK\1.3.280\bin\slangc.exe"

if not exist "..\spir-v" mkdir "..\spir-v"

"%BIN%" shader.slang -target spirv -profile spirv_1_4 -emit-spirv-directly -fvk-use-entrypoint-name -entry vertMain -entry fragMain -entry overlayVertMain -o ..\spir-v\shader.spv
