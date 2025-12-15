# Home Assistant Integration / Integrácia s Home Assistant

## Adding the Device / Pridanie zariadenia

1. Go to **Settings → Devices & Services** / Prejdite na **Nastavenia → Zariadenia a služby**
2. Click **Add Integration → ESPHome** / Kliknite **Pridať integráciu → ESPHome**
3. Enter device IP address / Zadajte IP adresu zariadenia
4. Enter encryption key from `esphome/secrets.yaml` / Zadajte šifrovací kľúč z `esphome/secrets.yaml`

## Available Entities / Dostupné entity

| Entity | Type | Description / Popis |
|--------|------|---------------------|
| `camera.dverobuch3000_kamera` | Camera | Live video feed / Živý video prenos |
| `binary_sensor.dverobuch3000_knock_sensor` | Binary Sensor | Knock detection / Detekcia klopania |
| `binary_sensor.dverobuch3000_door_state` | Binary Sensor | Door open/closed / Dvere otvorené/zatvorené |
| `binary_sensor.dverobuch3000_error_sensor` | Binary Sensor | System error / Chyba systému |
| `sensor.dverobuch3000_wifi_signal` | Sensor | WiFi RSSI (dBm) |
| `sensor.dverobuch3000_uptime` | Sensor | Device uptime / Doba behu |
| `button.dverobuch3000_restart` | Button | Restart device / Reštart zariadenia |

## Dashboard Card / Karta na dashboarde

This card shows door state with lock controls using Mushroom cards:

```yaml
type: vertical-stack
cards:
  - type: horizontal-stack
    cards:
      - type: custom:mushroom-template-card
        primary: Dvere
        icon: |-
          {% if is_state('binary_sensor.dverobuch3000_door_state', 'on') %}
            mdi:door-open
          {% elif is_state('lock.your_lock_entity', 'unlocked') %}
            mdi:door-closed
          {% elif is_state("lock.your_lock_entity", "locked") %}
            mdi:door-closed-lock
          {% elif is_state("lock.your_lock_entity", "unavailable") %}
            mdi:alert-octagram
          {% endif %}
        entity: lock.your_lock_entity
        secondary: |-
          {% if is_state('binary_sensor.dverobuch3000_door_state', 'on') %}
            Otvorené
          {% elif is_state('lock.your_lock_entity', 'unlocked') %}
            Odomknuté
          {% elif is_state("lock.your_lock_entity", "locked") %}
            Zamknuté
          {% endif %}
        hold_action:
          action: more-info
        tap_action:
          action: more-info
        color: |-
          {% if is_state('binary_sensor.dverobuch3000_door_state', 'on') %}
            #edbd2b
          {% elif is_state('lock.your_lock_entity', 'unlocked') %}
            #00ca8b
          {% elif is_state("lock.your_lock_entity", "locked") %}
            #f73543
          {% elif is_state("lock.your_lock_entity", "unavailable") %}
            #ff00d4
          {% endif %}
      - type: custom:mushroom-template-card
        primary: Odomknúť
        icon: mdi:lock-open-variant
        icon_color: "#00ca8b"
        tap_action:
          action: perform-action
          perform_action: lock.unlock
          confirmation:
            text: Odomknúť dvere?
          target:
            entity_id: lock.your_lock_entity
      - type: custom:mushroom-template-card
        primary: Zamknúť
        icon: mdi:lock
        tap_action:
          action: perform-action
          perform_action: lock.lock
          confirmation:
            text: Zamknúť dvere?
          target:
            entity_id: lock.your_lock_entity
        color: "#f73543"
```

## Advanced Automation with AI / Pokročilá automatizácia s AI

This automation uses Google AI to verify if someone is actually at the door before sending notifications. It also integrates with voice assistant for hands-free door unlocking.

Táto automatizácia používa Google AI na overenie či niekto skutočne stojí pri dverách pred odoslaním notifikácií. Integruje sa aj s hlasovým asistentom pre odomykanie bez použitia rúk.

```yaml
alias: Someone is knocking
description: >-
  Knock detected - use AI to check if someone is visible on camera,
  wait 2 seconds for door opening (false positive), send notification,
  and ask via voice assistant whether to unlock
triggers:
  - entity_id: binary_sensor.dverobuch3000_knock_sensor
    from: "off"
    to: "on"
    trigger: state
conditions:
  # Only trigger if door has been closed for at least 3 seconds
  - condition: state
    entity_id: binary_sensor.dverobuch3000_door_state
    state: "off"
    for:
      seconds: 3
actions:
  - parallel:
      # Branch 1: Wait for door opening (abort if door opens = false positive)
      - alias: Wait for door opening
        sequence:
          - wait_for_trigger:
              - entity_id: binary_sensor.dverobuch3000_door_state
                to: "on"
                trigger: state
            timeout:
              seconds: 2
          - choose:
              - conditions:
                  - condition: template
                    value_template: "{{ wait.trigger is not none }}"
                sequence:
                  - stop: Automation stopped - door opened (likely false positive)

      # Branch 2: AI verification of person on camera
      - alias: Check for person on camera with AI
        sequence:
          - action: ai_task.generate_data
            data:
              instructions: >-
                This is a view from my door camera. 
                Is there any person visible in the image?
              task_name: Person at door check
              attachments:
                media_content_id: media-source://camera/camera.dverobuch3000_kamera
                media_content_type: image/jpeg
              entity_id: ai_task.google_ai_task
              structure:
                visible_person:
                  description: Is there a visible person?
                  required: true
                  selector:
                    boolean: null
            response_variable: ai_response
          
          # Only continue if AI detected a person
          - condition: template
            value_template: "{{ ai_response.data.visible_person }}"
            alias: Person detected on camera
          
          - parallel:
              # Send mobile notification
              - alias: Send mobile notification
                sequence:
                  - action: notify.mobile_app_your_phone
                    data:
                      message: >-
                        {{ [
                          'Someone is knocking',
                          'Visitor at the door',
                          'Knock knock!',
                          'Someone at the door'
                        ] | random }}
                      data:
                        url: /lovelace/camera-view
                        attachment:
                          content-type: jpeg
                        push:
                          category: camera
                        entity_id: camera.dverobuch3000_kamera
                        actions:
                          - action: UNLOCK_DOOR
                            title: 🔓 Unlock door
                  
                  # Wait for notification action
                  - wait_for_trigger:
                      - event_type: mobile_app_notification_action
                        trigger: event
                    timeout:
                      minutes: 3
                    continue_on_timeout: false
                  
                  # Handle unlock action from notification
                  - choose:
                      - conditions:
                          - condition: template
                            value_template: "{{ wait.trigger.event.data.action == 'UNLOCK_DOOR' }}"
                        sequence:
                          - action: lock.unlock
                            target:
                              entity_id: lock.your_lock_entity

              # Voice assistant interaction (only when home)
              - alias: Ask via voice assistant
                sequence:
                  - condition: state
                    entity_id: person.your_person
                    state: home
                  - condition: time
                    after: "07:00:00"
                    before: "21:30:00"
                  - action: assist_satellite.ask_question
                    data:
                      question: Someone is knocking, should I unlock the door?
                      preannounce: false
                      entity_id: assist_satellite.your_voice_assistant
                      answers:
                        - id: unlock
                          sentences:
                            - yes
                            - yes unlock
                            - unlock the door
                            - open it
                            - sure
                        - id: deny
                          sentences:
                            - no
                            - don't unlock
                            - keep it locked
                            - no way
                    response_variable: voice_response
                  
                  - choose:
                      - conditions:
                          - condition: template
                            value_template: "{{ voice_response.id == 'unlock' }}"
                        sequence:
                          - action: lock.unlock
                            target:
                              entity_id: lock.your_lock_entity
                      - conditions:
                          - condition: template
                            value_template: "{{ voice_response.id == 'deny' }}"
                        sequence:
                          - action: assist_satellite.announce
                            data:
                              message: >-
                                {{ [
                                  "Alright, keeping the door locked.",
                                  "Got it, they can wait.",
                                  "Door stays locked.",
                                  "HODOR. HODOOR"
                                ] | random }}
                              preannounce: false
                            target:
                              entity_id: assist_satellite.your_voice_assistant

mode: parallel
max: 3
```

## Simple Knock Notification / Jednoduchá notifikácia pri zaklopaní

If you don't need AI verification, here's a simple automation:

```yaml
alias: Simple knock notification
trigger:
  - entity_id: binary_sensor.dverobuch3000_knock_sensor
    to: "on"
    trigger: state
action:
  - action: camera.snapshot
    target:
      entity_id: camera.dverobuch3000_kamera
    data:
      filename: /config/www/door_snapshot.jpg
  - delay: 1
  - action: notify.mobile_app_your_phone
    data:
      title: "🚪 Someone at the door!"
      message: "Knock detected"
      data:
        image: /local/door_snapshot.jpg
```

## Door Left Open Warning / Upozornenie na otvorené dvere

```yaml
alias: Door left open warning
trigger:
  - entity_id: binary_sensor.dverobuch3000_door_state
    to: "on"
    for:
      minutes: 5
    trigger: state
action:
  - action: notify.mobile_app_your_phone
    data:
      title: "⚠️ Door left open"
      message: "Front door has been open for 5 minutes"
```

## Required Components for AI Automation / Potrebné komponenty pre AI automatizáciu

- [Google Generative AI Integration](https://www.home-assistant.io/integrations/google_generative_ai_conversation/) for `ai_task.google_ai_task`
- [Mobile App](https://www.home-assistant.io/integrations/mobile_app/) for notifications
- [Voice Assistant](https://www.home-assistant.io/voice_control/) (optional) for voice control
- [Mushroom Cards](https://github.com/piitaya/lovelace-mushroom) (optional) for dashboard cards
