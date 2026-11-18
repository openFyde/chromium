#ifndef ASH_WEBUI_USB_IMAGER_UI_USB_IMAGER_UI_H_
#define ASH_WEBUI_USB_IMAGER_UI_USB_IMAGER_UI_H_

#include <memory>

#include "ash/webui/system_apps/public/system_web_app_ui_config.h"
#include "ash/webui/usb_imager_ui/mojom/usb_imager.mojom.h"
#include "ash/webui/usb_imager_ui/url_constants.h"
#include "chromeos/ash/components/system_web_apps/system_web_app_type.h"
#include "mojo/public/cpp/bindings/pending_receiver.h"
#include "mojo/public/cpp/bindings/pending_remote.h"
#include "mojo/public/cpp/bindings/receiver.h"
#include "ui/webui/mojo_web_ui_controller.h"

namespace content {
class WebUI;
}  // namespace content

namespace ash {

class UsbImagerPageHandler;
class UsbImagerUI;

class UsbImagerUIConfig : public SystemWebAppUIConfig<UsbImagerUI> {
 public:
  UsbImagerUIConfig()
      : SystemWebAppUIConfig(kChromeUIUsbImagerHost,
                             SystemWebAppType::kUsbImager) {}
};

class UsbImagerUI : public ui::MojoWebUIController,
                   public usb_imager::mojom::PageHandlerFactory {
 public:
  explicit UsbImagerUI(content::WebUI* web_ui);
  UsbImagerUI(const UsbImagerUI&) = delete;
  UsbImagerUI& operator=(const UsbImagerUI&) = delete;
  ~UsbImagerUI() override;

  void BindInterface(
      mojo::PendingReceiver<usb_imager::mojom::PageHandlerFactory> receiver);

 private:
  // usb_imager::mojom::PageHandlerFactory:
  void CreatePageHandler(
      mojo::PendingRemote<usb_imager::mojom::Page> page,
      mojo::PendingReceiver<usb_imager::mojom::PageHandler> handler) override;

  mojo::Receiver<usb_imager::mojom::PageHandlerFactory>
      page_factory_receiver_{this};
  std::unique_ptr<UsbImagerPageHandler> page_handler_;

  WEB_UI_CONTROLLER_TYPE_DECL();
};

}  // namespace ash

#endif  // ASH_WEBUI_USB_IMAGER_UI_USB_IMAGER_UI_H_
