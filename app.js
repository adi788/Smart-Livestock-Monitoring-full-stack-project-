const BROKER = "wss://broker.hivemq.com:8884/mqtt";
const SENSOR_TOPIC = "livestock/sensors";

const client = mqtt.connect(BROKER);

const alertBox = document.getElementById("alertBox");

client.on("connect", () => {

    console.log("MQTT Connected");

    document.getElementById("loadingScreen").style.display = "none";

    const status = document.getElementById("mqttStatus");
    status.className = "mqtt-status online";
    status.textContent = "Online";

    client.subscribe(SENSOR_TOPIC);
});

client.on("message", (_topic, message) => {

    let data;

    try {
        data = JSON.parse(message.toString());
    } catch {
        return;
    }

    // SENSOR VALUES
    document.getElementById("temperature").textContent =
        data.temperature.toFixed(1) + " C";

    document.getElementById("ammonia").textContent =
        data.ammonia.toFixed(0) + " ppm";

    document.getElementById("load").textContent =
        data.load.toFixed(2) + " kg";

    // STATUS CARDS
    document.getElementById("heaterStatus").textContent =
        data.hot_led ? "ON" : "OFF";

    document.getElementById("acStatus").textContent =
        data.cold_led ? "ON" : "OFF";

    document.getElementById("pumpStatus").textContent =
        data.pump ? "ON" : "OFF";

    // ALERTS
    let alerts = [];

    if (data.cold_led === 1)
        alerts.push("Temp is HIGH - AC is ON");

    if (data.hot_led === 1)
        alerts.push("Temp is LOW - Heater is ON");

    if (data.pump === 1)
        alerts.push("High Ammonia - Pump ON");

    if (data.load < 5)
        alerts.push("Food Load Low - Refill Needed");

    if (alerts.length > 0)
    {
        alertBox.textContent = alerts.join(" | ");
        alertBox.className = "alert danger";
    }
    else
    {
        alertBox.textContent = "All systems normal";
        alertBox.className = "alert safe";
    }

    // UPDATE TIME
    document.getElementById("lastUpdated").textContent =
        new Date().toLocaleTimeString();
});
