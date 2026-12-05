# What Wi-Fi CSI sensing actually shows

Research note, 2026-12-04. Prompted by [The Independent's article about Wi-Fi and human pose](https://www.independent.co.uk/tech/ai-wifi-artificial-intelligence-privacy-b2268882.html) and its source, [DensePose From WiFi](https://arxiv.org/abs/2301.00250).

## The raw measurement

Channel state information (CSI) measures the received channel response for individual Wi-Fi subcarriers when packets arrive. A CSI record is a series of complex values; each value has real and imaginary components, commonly visualized as **amplitude** and **phase**. Across time, these values make plots or heatmaps showing how the radio path changes. They do not arrive as pixels, a silhouette, or a room map. [Espressif's ESP32 CSI documentation](https://docs.espressif.com/projects/esp-idf/en/v5.4.2/esp32/api-guides/wifi.html) describes the per-subcarrier values and associated packet metadata.

Conceptually: `transmitter → walls, furniture, people, reflections → receiver → CSI time series`. Movement changes the mixture of radio paths, and a model can learn patterns in those changes. The measurement reflects the entire path and environment, so rearranged furniture, changed device positions, other moving people, or a different wall can change the pattern too.

## What the cited study output

The [CMU paper](https://arxiv.org/abs/2301.00250) used **three transmitting and three receiving antenna paths**, 30 subcarrier frequencies, and CSI sampled at 100 Hz. The model used amplitude and cleaned phase measurements to predict **2D body location, 17 keypoint heatmaps, and a dense body-part surface map**. Its figure of a person is the *model's inference* from radio measurements, trained using synchronized video-derived labels; it is not a direct Wi-Fi photograph. The authors explicitly say CSI values have no pixel-to-place correspondence.

The study's dataset covered office and classroom layouts, with 1–5 people. Same-layout testing gave substantially better results than testing on a layout held out from training; the reported human detection AP fell from 43.5 to 27.3 across those two protocols. The authors identified missed limb detail, unusual poses, and three or more people as failure cases. They described the demonstrated output as 2D pose and listed 3D body shape as future work. See the paper's [methods](https://ar5iv.labs.arxiv.org/html/2301.00250) and [results](https://arxiv.org/abs/2301.00250).

## Does this establish seeing through a wall?

The article's headline says “through walls.” The cited paper explains that Wi-Fi can pass through or around some occlusions, but its reported dataset and evaluation describe office/classroom layouts rather than a dedicated wall-separated test with through-wall accuracy. Therefore, **this paper does not establish reliable, exact pose reconstruction behind an arbitrary wall**. A wall-specific result needs an experiment that states the wall material, transmitter/receiver positions, training conditions, and accuracy in that setup. Radio-based through-wall pose studies exist, but their results do not automatically transfer to this Nokia router or an ESP32.

The sonar comparison is useful only loosely. Sonar sends sound and uses echo timing. Commodity Wi-Fi CSI sensing typically observes changes in the channel while normal packets cross between radio devices. A learned model may infer motion or pose from those changes, but it does not directly range every body point like a purpose-built imaging radar.

## What our hardware could show

The Nokia G-2425G-A can serve as an AP or controlled Wi-Fi transmitter. Its OpenWrt monitor interface has been created, but packet capture has not yet been documented, and monitor data is not itself CSI. This project's MT7603/MT7663 CSI access remains unverified. An ESP32 has a documented CSI receiver API, so the first practical result to pursue is a **CSI amplitude-over-time plot** for a fixed Nokia–ESP32 link: compare an empty/still room with one repeatable movement. Presence or motion classification may follow. A recognizable 2D skeleton would need much more measurement diversity, labeled training data, and validation across layouts.

Sources: [project hardware comparison](router-vs-esp32-radio-research.md), [ESP-CSI examples](https://github.com/espressif/esp-csi), and [DensePose From WiFi](https://arxiv.org/abs/2301.00250).
