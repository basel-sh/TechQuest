# Sentinel Vault: presentation design upgrade

## Recommendation

Use **Mintech - Interactive Morph Animated Digital Business Presentation** by fakhroo as the primary purchased-template candidate. Its public preview has white layouts, oversized sans-serif typography, asymmetric composition, and connected rounded tiles that can carry an architecture narrative. Keep the presentation in light mode; omit/recolor the dark layouts. The listing advertises 20+ layouts, editable placeholders, clickable navigation, and Morph animation for PowerPoint 2019/Microsoft 365. These are seller claims; the paid PPTX was not downloaded or playback-tested.

Product: https://graphicriver.net/item/mintech-interactive-morph-animated-digital-business-presentation-powerpoint-template/52786488

Preview sheets:
- https://s3.envato.com/files/502344303/Slider1.jpg
- https://s3.envato.com/files/502344303/Slider2.jpg

Displayed price during research: USD 19, excluding applicable tax/fees. Purchasing was not authorized or performed.

**Phonnost - Interactive 3D Morph Animated Phone Mockup Presentation**, also by fakhroo, is the strongest complementary reference for the mobile-app section. Its public preview shows white slides with large angled phones, bold black typography, thin editorial grid lines, and yellow accents. The listing advertises 20+ layouts and Morph for PowerPoint 2019/Microsoft 365. It is too phone-focused to use unchanged for every hardware/FSM slide. A second purchase is optional; one coherent base design plus a custom app slide is enough.

Product: https://graphicriver.net/item/phonnost-interactive-3d-morph-animated-phone-mockup-presentation-powerpoint-template/53402006

Preview: https://s3.envato.com/files/506806388/PIS/Slider1.jpg

Displayed price during research: USD 13, excluding applicable tax/fees. Preview model images are not included according to the listing. Neither paid file nor its motion was tested.

**Free alternative:** Slidesgo's Technology Pitch Deck. The page describes a white technology pitch deck editable in PowerPoint. The free version requires retaining attribution. Animation is not established by that listing; add and test the necessary PowerPoint motion separately.

https://slidesgo.com/theme/technology-pitch-deck

## What the current presentation needs

The inspected RAB_Sentinel_Vault.pptx has 18 slides: 12 main and 6 appendix. It has no embedded photos and no object-animation timing trees, although all 18 slides contain transition markup. An alternate renderer produced slide images successfully; native PowerPoint automation could not open the original during this inspection. Native slideshow compatibility remains unverified and should be checked before the competition.

Rendered cover, component map, and phone slide show consistent light backgrounds, navy text, and teal/blue accents. They are readable but visually conservative: repeated rounded cards, small secondary labels, an illustrated safe, and an illustrative phone layout rather than actual app imagery. The current architecture and app slides resemble reference documentation more than a product demonstration.

Preserve the factual content and three-speaker timing. Redesign composition, visual hierarchy, and motion. Changing colors alone will not make the presentation feel substantially different.

## Concrete redesign direction

Create a light-mode technology product presentation with engineering credibility. Use mostly white, charcoal/near-black type, one teal accent and a very small amount of amber/red for status. Use bold sans-serif titles rather than the current serif headline treatment. Give the actual hardware and actual application much more space.

1. **Opening:** a large real prototype cutout/photo and a real app screen together, with the title occupying about one third of the slide. A conceptual safe drawing must not impersonate the actual prototype.
2. **Authentication:** one continuous path that progresses on click: PIN, fresh light action, authorized latch opening. Keep the audience's focus on one active stage.
3. **Components:** arrange labeled component images around one ESP32. Highlight the relevant connection as the speaker explains its purpose. Add a small I2C/ADC/PWM label, rather than putting every pin on the main slide.
4. **Power:** draw the actual 5 V and 3.3 V branches plus common ground. Use animation to trace the branches. Avoid unsupported claims of electrical isolation.
5. **FSM:** one large readable state diagram. Move the active marker through the normal path, then introduce the fault-priority path in red. Build it manually if the template has no suitable native diagram.
6. **Signal quality:** show a labeled illustrative LDR signal crossing the two thresholds, then hold for 300 ms. Do not invent a measured oscilloscope trace.
7. **Scheduling:** animate separate control and network lanes. A third small guard lane explains the independent heartbeat check. Avoid generic business charts.
8. **Recovery:** show a power interruption, retained NVS record, validation, and the two required restore paths. One sequence per click.
9. **Telemetry:** one status packet travels from the ESP32 to the broker and branches to the portal and phone. Distinguish QoS0 status from QoS1 recovery without filling the slide with protocol detail.
10. **Mobile reveal:** replace the illustrative phone card with a real app screenshot. Use a large phone mockup, with short callouts for status, ADC, attempts, and recovery. A subtle phone turn/zoom can make this the visual highlight.
11. **Demonstration:** give the real prototype and phone the full visual field. Keep instructions minimal and put detailed evidence qualifications into notes/appendix without concealing known limitations.
12. **Closing:** return to the same hardware-plus-phone composition as the cover, with the three final ideas. This makes the visual story feel connected.

Use 2-4 presenter-controlled builds per slide. A few planned Morph sequences are more useful than applying the same transition to unrelated layouts. Keep all final states legible in a PDF fallback. Remove stock revenue, market share, ROI, and growth numbers from purchased layouts; replace only with supported technical content.

## Paste into Claude

"Redesign our existing Sentinel Vault presentation using this design addendum and the complete project brief. Use Mintech's light layouts as the selected template candidate if we provide a licensed file; use Phonnost as the mobile-section reference if we provide that licensed file. Without the actual template files, create an original design using the general principles here rather than claiming you used those templates or copying their artwork. Build a visually striking light-mode engineering product presentation with actual hardware/app visuals, bold typography, large diagrams, presenter-controlled builds, and deliberate Morph sequences. Preserve the 10-minute three-speaker pitch plus five-minute Q&A. Replace repetitive text cards and illustrative app placeholders. Keep every technical claim accurate and all text editable. Verify the delivered deck opens and plays correctly in PowerPoint, and provide a static fallback."
