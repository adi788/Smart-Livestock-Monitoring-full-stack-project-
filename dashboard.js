function random(min,max){
  return Math.floor(Math.random()*(max-min+1))+min;
}

function updateData(){
  document.getElementById("temp").innerText = random(20,40);
  document.getElementById("humidity").innerText = random(40,90);
  document.getElementById("water").innerText = random(10,100);
  document.getElementById("feed").innerText = random(10,100);
  document.getElementById("hygiene").innerText = random(50,100);
  document.getElementById("livestock").innerText = random(80,150);
}

setInterval(updateData,3000);
updateData();

function showAlert(){
  alert("Action Activated Successfully");
}

function logout(){
  window.location.href="login.html";
}

function updateClock(){
  document.getElementById("clock").innerText = new Date().toLocaleTimeString();
}
setInterval(updateClock,1000);
const ctx = document.getElementById('tempChart');
new Chart(ctx, {
  type: 'line',
  data: {
    labels: ['1','2','3','4','5','6'],
    datasets: [{
      label: 'Temperature Trend',
      data: [22,25,28,30,27,29],
      borderColor: '#1ABC9C'
    }]
  }
});