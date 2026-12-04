<p align="center">
Welcome to the OpenNet project
</p>
<p align="center">
  <img src="./OpenNet/Assets/AppIcons/StoreLogo.scale-400.png" alt="OpenNet Banner" heigth="200"/>
</p>

[简体中文](README_zh-CN.md)

## Overview

Our current framework is WinUI3 with C++/WinRT. Using WinUI3 allows us to create modern Windows applications with a contemporary look and feel, while C++/WinRT provides improved user experience and performance.  
Currently, we plan to run only on Windows. Cross-platform support may be considered in the future (for cross-platform native apps using the MAUI build system and cross-platform calls via P/Invoke).  
The main open-source library we currently use are `libtorrent` and `aria2`. 

### Get the latest release from the store
[Go to Microsoft Store web page!](https://apps.microsoft.com/detail/9nhbtsz6s5z2) | <a href="https://get.microsoft.com/installer/download/9nhbtsz6s5z2?referrer=appbadge" target="_self"><img src="https://get.microsoft.com/images/en-us%20light.svg" width="200"/></a>

## Support platforms
- windows 11 ARM64/x64
- windows 10 is not in the support plan, but it can still run but may occur some issues, include core functions/RPC calling error, UI display issues, report them if you have one. But they're unlikely to be fixed。

## How to build the debug project

1. Development environment requirements

* Windows 11 25H2 or later — we recommend using the latest version of Windows 11.
* Visual Studio 2026 (Latest, at least 18.11+).
* More than 64GB RAM is adviced(at least 16GB or increase your machine virtual memory - Auto management is not stable). Machine with less RAM may still build the project, but your code and debug experience may be impacted.
* Workloads: C++ Desktop Development, WinUI Desktop Development, and C++ WinUI app tools.
* Windows 11 SDK (10.0.26100.0+)
* MSVC v145/MSVC preview(or open solution and follow vs install prompts, the [MSVC Build Tools version](https://learn.microsoft.com/cpp/overview/compiler-versions#version-macros) needs V14.52+, older version will fail in compilation with module or other issues)
* `vcpkg` package manager (the VS-integrated version is acceptable, adviced self-installed with custom path in the VS options to get up to date version of the vcpkg.exe, check issue [here](https://github.com/microsoft/vcpkg/issues/41479))
* You may need to have [vcpkg](https://vcpkg.io/) installed and integrate setup for msbuild. See [this documentation for guide](https://learn.microsoft.com/vcpkg/get_started/get-started-msbuild?pivots=shell-powershell).

2. Build the project 

* Open Visual Studio and choose to clone the repository.
* Enter the project's Git repository URL and choose a local path with more than 100GB free space (x64typical: vcpkg:20GB (single-platform build x86, ARM64 may require doubling), OpenNet:20GB - related to C++ cache size, nuget:5-10GB, Visual Studio:20-30GB) and short path as the cl couldn't handle long path https://developercommunity.visualstudio.com/t/compiler-cant-find-source-file-in-path/10221576 (Strongly advise fast SSD/ReFS [Dev Drive for Performance Improvements](https://devblogs.microsoft.com/visualstudio/devdrive/) [Usage doc](https://learn.microsoft.com/windows/dev-drive/)). Avoid spaces and non-ASCII characters in the path, as some older dependencies may fail. Then click "Clone". If your network is unreliable, consider using SSH or a TUN proxy for Git.
* Init the submodules by running the following command in the directory of the cloned repository:
  ```bash
  git submodule update --init --recursive
  ```
  How to update:
  ```bash
  git submodule update --remote --merge
  ```
* Open OpenNet.slnx in Visual Studio.
* In Solution Explorer, ensure the bolded project is `OpenNet` and configured as the startup project.
* Click the green Start button to begin debugging and launch the application.
* On first run, the application will automatically download required NuGet and `vcpkg` dependencies and build them. This may take some time depending on configuration (around 30–100 minutes). Since `vcpkg` is hosted on GitHub, use a proxy if your network is restricted.

3. Debugging

* For windows app sdk/winui related debugging: I recommend clone the [microsoft-ui-xaml repo](https://github.com/microsoft/microsoft-ui-xaml) and check out the same branch as the one used in OpenNet (framework app will always use the latest version installed in the system, do check the version)
you don't need to build the `microsoft-ui-xaml` project, set the target src folder as the source path in the VS->Debug->Debug Source File. 
* For winui-essential: You may need to set the pdb path ("C:\Users\<username>\.nuget\packages\winuiessential.winui3\<version>\lib\native\<config>\<architecture>\WinUI3Package.pdb") in the VS->Tools->Options->Debugging->Symbols, or you can build the winui-essential project and set the pdb path to the output folder.

## Features

* Support for downloading via BitTorrent using `.torrent` files/magnet links and http/https download.
* RSS subscription and automatic downloading.
* Integrated webui experience.
* Nat tools to check network status.

## Preview
**NOT THE FINAL PRODUCT**

![TasksDownloadSpeedGraph](docs/assets/TasksDownloadSpeedGraph.png)
![TasksFiles](docs/assets/TasksFiles.png)
![TasksPagePeers](docs/assets/TasksPagePeers.png)

## Roadmap

* Support for HTTP/HTTPS/FTP file downloads.
* Support for automatic NAT traversal.
* Support for user login and multi-user management.

## Learn about the project
[![Ask DeepWiki](https://deepwiki.com/badge.svg)](https://deepwiki.com/hoshiizumiya/OpenNet)

## 🌍 Localization

OpenNet uses [Crowdin](https://crowdin.com/project/opennet/) as a client text translation platform where you can submit translated text for languages you are familiar with.
We are grateful to every community member who has contributed to OpenNet and welcome more friends to participate in this project.  
[![Crowdin](https://badges.crowdin.net/opennet/localized.svg)](https://crowdin.com/project/opennet) 

## Special thanks

MVVM framework: @https://github.com/AlexAdasCca

## ⚙️ Tech Stack

- [aria2/aria2](https://github.com/aria2/aria2)
- [arvidn/libtorrent](https://github.com/arvidn/libtorrent)
- [boost-ext/di](https://github.com/boost-ext/di)
- [boostorg/asio](https://github.com/boostorg/asio)
- [boostorg/beast](https://github.com/boostorg/beast)
- [dotnet/runtime](https://github.com/dotnet/runtime)
- [getsentry/sentry-native](https://github.com/getsentry/sentry-native)
- [HO-COOH/WinUIEssentials](https://github.com/HO-COOH/WinUIEssentials)
- [lgztx96/CommunityToolkit.WinUI](https://github.com/lgztx96/CommunityToolkit.WinUI)
- [microsoft/vs-validation](https://github.com/microsoft/vs-validation)
- [microsoft/WindowsAppSDK](https://github.com/microsoft/WindowsAppSDK)
- [microsoft/microsoft-ui-xaml](https://github.com/microsoft/microsoft-ui-xaml)
- [microsoft/vcpkg](https://github.com/microsoft/vcpkg)
- [Millennium-Science-Technology-R-D-Inst/OpenNet.Server](https://github.com/Millennium-Science-Technology-R-D-Inst/OpenNet.Server)
- [Millennium-Science-Technology-R-D-Inst/OpenNet.Traversal](https://github.com/Millennium-Science-Technology-R-D-Inst/OpenNet.Traversal)
- [Millennium-Science-Technology-R-D-Inst/WinUI3-cppwinrt-MVVM](https://github.com/Millennium-Science-Technology-R-D-Inst/WinUI3-cppwinrt-MVVM)
- [openssl/openssl](https://github.com/openssl/openssl)
- [PBH-BTN/PeerBanHelper](https://github.com/PBH-BTN/PeerBanHelper)
- [ProjectMile/Mile.Aria2](https://github.com/ProjectMile/Mile.Aria2)
- [sqlite/sqlite](https://github.com/sqlite/sqlite) 

Tip: There are more dependencies used in the project, they're not all listed.

## 📈 Development
![Alt](https://repobeats.axiom.co/api/embed/94389f8accb0f98aa0a71cbbc5efd10ff6152bc7.svg "Repobeats analytics image")

## Star History
<a href="https://www.star-history.com/?repos=hoshiizumiya%2FOpenNet&type=date&legend=top-left">
 <picture>
   <source media="(prefers-color-scheme: dark)" srcset="https://api.star-history.com/chart?repos=hoshiizumiya/OpenNet&type=date&theme=dark&legend=top-left&sealed_token=8qJLBt5Sgjh6datJom0AhvyH_QtUHNJSuGq1GCNihQ2ftZAjGs4r9jHYoHHrcAr4thNhwAcVE8FJLDNEYeqmx_m2EvWDF4RTiMItU6No_dbfhtzgd1KWRw" />
   <source media="(prefers-color-scheme: light)" srcset="https://api.star-history.com/chart?repos=hoshiizumiya/OpenNet&type=date&legend=top-left&sealed_token=8qJLBt5Sgjh6datJom0AhvyH_QtUHNJSuGq1GCNihQ2ftZAjGs4r9jHYoHHrcAr4thNhwAcVE8FJLDNEYeqmx_m2EvWDF4RTiMItU6No_dbfhtzgd1KWRw" />
   <img alt="Star History Chart" src="https://api.star-history.com/chart?repos=hoshiizumiya/OpenNet&type=date&legend=top-left&sealed_token=8qJLBt5Sgjh6datJom0AhvyH_QtUHNJSuGq1GCNihQ2ftZAjGs4r9jHYoHHrcAr4thNhwAcVE8FJLDNEYeqmx_m2EvWDF4RTiMItU6No_dbfhtzgd1KWRw" />
 </picture>
</a>

## Contribute

MVVM framework: @https://github.com/AlexAdasCca
