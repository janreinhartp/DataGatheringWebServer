let chart = null;

function updateCurrentValues(data) {
    if (!data || data.length === 0) return;
    
    const latest = data[0];
    document.getElementById('waterTempIn').textContent = latest.waterTempIn;
    document.getElementById('waterTempOut').textContent = latest.waterTempOut;
    document.getElementById('waterFlowRate').textContent = latest.waterFlowRate;
    document.getElementById('airIntakeTemp').textContent = latest.airIntakeTemp;
    document.getElementById('airIntakeFlow').textContent = latest.airIntakeFlow;
    document.getElementById('airExhaustTemp').textContent = latest.airExhaustTemp;
    document.getElementById('airExhaustFlow').textContent = latest.airExhaustFlow;
    document.getElementById('rpm').textContent = latest.rpm;
    document.getElementById('gasFlowRate').textContent = latest.gasFlowRate;
    document.getElementById('voltage').textContent = latest.voltage;
    document.getElementById('ampere').textContent = latest.ampere;
    document.getElementById('loadCell').textContent = latest.loadCell;
}

function updateChart(data) {
    const ctx = document.getElementById('dataChart').getContext('2d');
    
    if (chart) {
        chart.destroy();
    }
    
    const datasets = [
        { label: 'Water Temp In', data: [], borderColor: 'rgb(255, 99, 132)' },
        { label: 'Water Temp Out', data: [], borderColor: 'rgb(54, 162, 235)' },
        { label: 'Water Flow', data: [], borderColor: 'rgb(75, 192, 192)' },
        { label: 'RPM', data: [], borderColor: 'rgb(153, 102, 255)' }
    ];
    
    const labels = data.map(d => d.dateTime);
    datasets[0].data = data.map(d => d.waterTempIn);
    datasets[1].data = data.map(d => d.waterTempOut);
    datasets[2].data = data.map(d => d.waterFlowRate);
    datasets[3].data = data.map(d => d.rpm);
    
    chart = new Chart(ctx, {
        type: 'line',
        data: {
            labels: labels,
            datasets: datasets
        },
        options: {
            responsive: true,
            scales: {
                x: {
                    display: true,
                    title: {
                        display: true,
                        text: 'Time'
                    }
                },
                y: {
                    display: true,
                    title: {
                        display: true,
                        text: 'Value'
                    }
                }
            }
        }
    });
}

async function fetchLatestData() {
    try {
        const response = await fetch('/api/latest?count=50');
        const data = await response.json();
        updateCurrentValues(data);
        updateChart(data);
    } catch (error) {
        console.error('Error fetching latest data:', error);
    }
}

async function fetchDateRangeData() {
    const fromDate = document.getElementById('dateFrom').value;
    const toDate = document.getElementById('dateTo').value;
    
    if (!fromDate || !toDate) {
        alert('Please select both start and end dates');
        return;
    }
    
    try {
        const response = await fetch(`/api/range?from=${fromDate}&to=${toDate}`);
        const data = await response.json();
        updateCurrentValues(data);
        updateChart(data);
    } catch (error) {
        console.error('Error fetching date range data:', error);
    }
}

// Initial data load
document.addEventListener('DOMContentLoaded', fetchLatestData);

// Auto-refresh every 30 seconds
setInterval(fetchLatestData, 30000);