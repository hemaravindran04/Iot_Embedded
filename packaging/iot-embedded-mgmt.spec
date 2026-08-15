Name:           iot-embedded-mgmt
Version:        1.0.0
Release:        1%{?dist}
Summary:        IoT-based embedded management system firmware components
License:        MIT
Source0:        %{name}-%{version}.tar.gz
BuildRequires:  gcc, make

%description
Firmware-level components for WiFi, Zigbee and PAN protocol stacks with
interrupt-driven data flow handling and AES-secured cloud telemetry
pipeline, packaged for deployment via RPM-compatible build tooling.

%prep
%setup -q

%build
make CFLAGS="%{optflags} -std=c11 -Iinclude" demo

%install
mkdir -p %{buildroot}%{_bindir}
install -m 0755 build/iot_demo %{buildroot}%{_bindir}/iot-demo

%files
%{_bindir}/iot-demo

%changelog
* Mon Jan 01 2024 IoT Firmware Team <firmware@example.com> - 1.0.0-1
- Initial packaged release: WiFi/Zigbee/PAN protocol stacks, AES-secured
  telemetry demo, and Python-based regression suite.
