#!/usr/bin/env python3
"""Hello GOS - a minimal app that follows the GOS design guidelines. License: MIT"""
import gi
gi.require_version("Gtk", "3.0")
from gi.repository import Gtk


class HelloWindow(Gtk.Window):
    def __init__(self):
        super().__init__(title="Hello GOS")
        self.set_default_size(420, 300)

        header = Gtk.HeaderBar(title="Hello GOS", show_close_button=True)
        about = Gtk.Button.new_from_icon_name("help-about-symbolic", Gtk.IconSize.BUTTON)
        about.connect("clicked", self.on_about)
        header.pack_end(about)
        self.set_titlebar(header)

        box = Gtk.Box(orientation=Gtk.Orientation.VERTICAL, spacing=16, margin=28)
        title = Gtk.Label(xalign=0)
        title.set_markup("<span size='x-large' weight='bold'>Welcome to GOS</span>")
        box.pack_start(title, False, False, 0)
        box.pack_start(Gtk.Label(label="This app uses the system theme, so it follows\n"
                                       "your accent colour and dark mode automatically.", xalign=0), False, False, 0)
        self.entry = Gtk.Entry(placeholder_text="Your name")
        box.pack_start(self.entry, False, False, 0)
        btn = Gtk.Button(label="Say hello")
        btn.get_style_context().add_class("suggested-action")
        btn.connect("clicked", self.on_hello)
        box.pack_start(btn, False, False, 0)
        self.result = Gtk.Label(xalign=0)
        box.pack_start(self.result, False, False, 0)
        self.add(box)

    def on_hello(self, _btn):
        self.result.set_text("Hello, %s!" % (self.entry.get_text().strip() or "world"))

    def on_about(self, _btn):
        Gtk.AboutDialog(transient_for=self, program_name="Hello GOS", version="1.0.0",
                        comments="An example GOS app", license_type=Gtk.License.MIT_X11,
                        logo_icon_name="gos-logo").run()


if __name__ == "__main__":
    win = HelloWindow()
    win.connect("destroy", Gtk.main_quit)
    win.show_all()
    Gtk.main()
