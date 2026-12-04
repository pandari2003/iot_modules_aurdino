// Define pins
const int trigPin = 9;
const int echoPin = 10;

// Variables for calculation
long duration;
float distanceCm;

void setup() {
  pinMode(trigPin, OUTPUT); // Sets the trigPin as an Output
  pinMode(echoPin, INPUT);  // Sets the echoPin as an Input
  Serial.begin(9600);       // Starts the serial communication
}

void loop() {
  // 1. Clear the trigPin
  digitalWrite(trigPin, LOW);
  delayMicroseconds(2);

  // 2. Trigger the sensor by setting trigPin HIGH for 10 microseconds
  digitalWrite(trigPin, HIGH);
  delayMicroseconds(10);
  digitalWrite(trigPin, LOW);

  // 3. Read the echoPin (returns sound wave travel time in microseconds)
  duration = pulseIn(echoPin, HIGH);

  // 4. Calculate the distance
  // Speed of sound = 343 m/s = 0.0343 cm/µs
  // Divide by 2 because the sound travels to the object and bounces back
  distanceCm = duration * 0.0343 / 2;

  // 5. Print the distance on the Serial Monitor
  Serial.print("Distance: ");
  Serial.print(distanceCm);
  Serial.println(" cm");

  delay(500); // Wait half a second before next reading
}
