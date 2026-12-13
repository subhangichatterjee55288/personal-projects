let submissionCount = 0; // Track the number of submissions
let aggregationCount = 0; // Track the number of aggregations
const previousSubmissions = []; // Array to store previous submissions

// Function to update the submission and aggregation count on the webpage
function updateCounts() {
    document.getElementById('submissionCount').innerText = `Submissions: ${submissionCount}`;
    document.getElementById('aggregationCount').innerText = `Aggregations: ${aggregationCount}`;
}

// Event listener for submit button click
document.getElementById('submitBtn').addEventListener('click', async () => {
    // Fetch all values
    const clientId = document.getElementById('clientId').value;
    const adCategory = document.getElementById('adCategory').value;
    const viewsInput = document.getElementById('views');
    const likesInput = document.getElementById('likes');
    const sharesInput = document.getElementById('shares');
    const views = parseInt(viewsInput.value);
    const likes = parseInt(likesInput.value);
    const shares = parseInt(sharesInput.value);
    const platformUrl = document.getElementById('platformUrl').value;
    const selectedPlatform = document.querySelector('input[name="platform"]:checked');
    const errorMessage = document.getElementById('errorMessage');
    const youtubeRegex = /^(https?:\/\/)?(www\.)?(youtube\.com|youtu\.be)\/.+$/;
    const facebookRegex = /^(https?:\/\/)?(www\.)?facebook\.com\/.+$/;
    const linkedinRegex = /^(https?:\/\/)?(www\.)?linkedin\.com\/.+$/;

    // Real-time validation to allow only positive integers
    function validateInput(input) {
        input.value = input.value.replace(/[^0-9]/g, ''); // Remove non-numeric characters
    }

    // Attach validation on input to each field
    viewsInput.addEventListener('input', () => validateInput(viewsInput));
    likesInput.addEventListener('input', () => validateInput(likesInput));
    sharesInput.addEventListener('input', () => validateInput(sharesInput));

    // Validate numeric inputs before submission
    if (isNaN(views) || isNaN(likes) || isNaN(shares) || views < 0 || likes < 0 || shares < 0) {
        errorMessage.textContent = "Please enter valid positive integers for Views, Likes, and Shares.";
        errorMessage.style.display = 'block';
        return;
    }

    errorMessage.style.display = 'none';

    // Check uniqueness of submission
    if (!isUniqueSubmission(adCategory, views, likes, shares, platformUrl)) {
        alert("This submission is a duplicate and cannot be added.");
        return;
    }

    // Check that views > likes and views > shares
    if (views <= likes || views <= shares) {
        errorMessage.textContent = "Number of views must be greater than both the number of likes and the number of shares.";
        errorMessage.style.display = 'block';
        return;
    }

    // Ensure client ID and platform selection
    if (!clientId || !selectedPlatform) {
        alert("Please complete all required fields.");
        return;
    }

    // Validate URL based on selected platform
    let isUrlValid = false;
    if (selectedPlatform.value === "youtube") isUrlValid = youtubeRegex.test(platformUrl);
    else if (selectedPlatform.value === "facebook") isUrlValid = facebookRegex.test(platformUrl);
    else if (selectedPlatform.value === "linkedin") isUrlValid = linkedinRegex.test(platformUrl);

    if (!isUrlValid) {
        errorMessage.textContent = "Invalid URL! Please enter a valid YouTube, Facebook, or LinkedIn URL.";
        errorMessage.style.display = 'block';
        return;
    }

    errorMessage.style.display = 'none';

    // Log data to check if values are correct
    console.log({ clientId, views, likes, shares, platformUrl, platform: selectedPlatform.value });

    // Dummy model parameters for submission
    const localModelParams = {
        weights: [Math.random(), Math.random(), Math.random()],
    };

    try {
        const response = await fetch('/api/submit_model', {
            method: 'POST',
            headers: { 'Content-Type': 'application/json' },
            body: JSON.stringify({
                local_model_params: localModelParams,
                client_id: clientId,
                views,
                likes,
                shares,
            }),
        });

        const data = await response.json();
        document.getElementById('message').innerText = data.message;
        console.log("Submission response:", data);

        // Add submission to previousSubmissions if unique
        previousSubmissions.push({ adCategory, views, likes, shares, platformUrl });

        submissionCount++;
        if (submissionCount >= 5) {
            activateButtons();
            disableSubmitButton();
            // Update counts on the page
            updateCounts();
            await aggregateModels();
            submissionCount = 0;
        }

        // Update counts on the page
        updateCounts();

    } catch (error) {
        console.error("Error submitting model:", error);
    }
});

// Function to check if the submission is unique
function isUniqueSubmission(adCategory, views, likes, shares, platformUrl) {
    return !previousSubmissions.some(submission =>
        submission.adCategory === adCategory &&
        submission.views === views &&
        submission.likes === likes &&
        submission.shares === shares &&
        submission.platformUrl === platformUrl
    );
}

// Function to activate buttons after 5 submissions
function activateButtons() {
    document.getElementById('updatePreferenceBtn').disabled = false;
    document.getElementById('getPreferencesBtn').disabled = false;
    document.getElementById('getRewardsBtn').disabled = false;
}

// Function to disable the Submit Model button
function disableSubmitButton() {
    document.getElementById('submitBtn').disabled = true;
}

// Function to call the aggregate endpoint
async function aggregateModels() {
    try {
        const response = await fetch('/api/aggregate', {
            method: 'POST',
            headers: {
                'Content-Type': 'application/json',
            },
        });

        const data = await response.json();

        // Display message in an alert
        alert("Message: " + JSON.stringify(data));

        // Increase aggregation count
        aggregationCount++;
        updateCounts();

        // Check if the aggregation count has reached the limit
        if (aggregationCount >= 12) {
            disableButtons();
            alert("You have reached the maximum number of aggregations. Some functions are now disabled. You should renew subscription.");
        }

    } catch (error) {
        console.error("Error aggregating models:", error);
        alert("An error occurred during aggregation: " + error.message);
    }
}

// Function to disable buttons
function disableButtons() {
    document.getElementById('updatePreferenceBtn').disabled = true;
    document.getElementById('getPreferencesBtn').disabled = true;
    document.getElementById('getRewardsBtn').disabled = true;
}

// Function to update user preference
function submitPreference() {
    const clientId = document.getElementById('clientId').value;
    const privateKey = document.getElementById('privateKey').value;

    return fetch('/update_preference', {
        method: 'POST',
        headers: {
            'Content-Type': 'application/json',
        },
        body: JSON.stringify({
            private_key: privateKey,
            client_id: clientId
        })
    })
    .then(response => response.json())
    .then(data => {
        console.log(data);
        if (data.error) {
            alert('Error: ' + data.error);
        } else {
            alert('Transaction Hash: ' + data.transaction_hash);
            disableButtonAfterPress('updatePreferenceBtn');
            return true;  // Indicate success
        }
    })
    .catch(error => {
        console.error('Error:', error);
        alert('An error occurred');
        return false;  // Indicate failure
    });
}

// Function to get user rewards
function getUserRewards() {
    const clientId = document.getElementById('clientId').value;
    return fetch(`/get_user_rewards?user_address=${encodeURIComponent(clientId)}`)
    .then(response => response.json())
    .then(data => {
        console.log('Raw rewards data:', data.rewards); // Log the raw data
        console.log('Type of rewards:', typeof data.rewards); // Check the type of rewards

        if (data.error) {
            alert('Error: ' + data.error);
        } else {
            // Ensure rewards are parsed as a number
            const rewardsInWei = typeof data.rewards === 'string' ? parseFloat(data.rewards) : data.rewards;
            const rewardsInEther = rewardsInWei / 1e18; // Convert from wei to ether

            // Format to integer if desired
            document.getElementById("rewardsResult").innerText = 'Rewards: ' + rewardsInEther.toFixed(0);

            disableButtonAfterPress('getRewardsBtn');
            document.getElementById('submitBtn').disabled = false;
            alert('Rewards fetched successfully!');
            return true;
        }
    })
    .catch(error => {
        console.error('Error:', error);
        alert('An error occurred');
    });
}

function getUserPreferences() {
    const clientId = document.getElementById('clientId').value;
    
    return fetch(`/get_user_preferences?user_address=${encodeURIComponent(clientId)}`)
    .then(response => response.json())
    .then(data => {
        console.log('Raw preferences data:', data.preferences); // Log the raw data
        console.log('Type of preferences:', typeof data.preferences); // Check the type of preferences

        // Check if there's an error in the response
        if (data.error) {
            alert('Error: ' + data.error);
        } else {
            document.getElementById("preferencesResult").innerText = 
    'Ad Preference: ' + (data.ad_preference === 1 ? 'High' : 'Low') + 
    ', Timestamp: ' + data.timestamp;

           disableButtonAfterPress('getPreferencesBtn');
           alert('Preferences fetched successfully!');
           return true;
             
        }
    })
    .catch(error => {
        console.error('Error:', error);
        alert('An error occurred while fetching user preferences.');
    });
}

// Show Pop-up Modal with custom message
function showPopup(message) {
    const modal = document.getElementById("popupModal");
    const popupMessage = modal.querySelector("#popupMessage");
    popupMessage.textContent = message;
    modal.style.display = "flex";
}

// Close Pop-up Modal
function closePopup() {
    const modal = document.getElementById("popupModal");
    modal.style.display = "none";
}

// Handle button click for submission
const submitBtn = document.querySelector("button");
submitBtn.addEventListener("click", function() {
    showPopup("Your form has been submitted!");  // Display pop-up after button click
});

const sounds = {
    update: new Audio('assets_sounds/beep-6-96243.mp3'),
    textInput: new Audio('assets_sounds/beep-sound-8333.mp3'),
    numberChange: new Audio('assets_sounds/menu-button-89141.mp3'),
    dropdownSelect: new Audio('assets_sounds/button-305770.mp3'),
    submitLogout: new Audio('assets_sounds/short-beep-tone-47916.mp3'),
};

// Helper to play a sound safely
function playSound(audio) {
    if (audio && typeof audio.play === 'function') {
        audio.currentTime = 0;
        audio.play();
    }
}

// Text inputs (Client ID, URL, Private Key)
['clientId', 'platformUrl', 'privateKey'].forEach(id => {
    const el = document.getElementById(id);
    if (el) el.addEventListener('input', () => playSound(sounds.textInput));
});

// Number inputs (Views, Likes, Shares)
['views', 'likes', 'shares'].forEach(id => {
    const el = document.getElementById(id);
    if (el) el.addEventListener('input', () => playSound(sounds.numberChange));
});

// Dropdowns (Ad Category, Platform)
['adCategory', 'platform'].forEach(id => {
    const el = document.getElementById(id);
    if (el) el.addEventListener('change', () => playSound(sounds.dropdownSelect));
});

// Buttons: Submit Model, Logout
['submitBtn', 'logoutButton'].forEach(id => {
    const el = document.getElementById(id);
    if (el) el.addEventListener('click', () => playSound(sounds.submitLogout));
});

// Update / Get buttons (Play update sound)
['updatePreferenceBtn', 'getPreferencesBtn', 'getRewardsBtn'].forEach(id => {
    const el = document.getElementById(id);
    if (el) {
        el.addEventListener('click', () => playSound(sounds.update));
    }
});

// Automatic sound trigger when the buttons are enabled
function checkAndPlaySound(button, sound) {
    if (button && !button.disabled) {
        playSound(sound);  // Play the sound when the button is enabled
    }
}

// Create a MutationObserver to detect changes in the 'disabled' attribute for the buttons
const observer = new MutationObserver((mutationsList, observer) => {
    for (const mutation of mutationsList) {
        if (mutation.type === 'attributes' && mutation.attributeName === 'disabled') {
            // Check for each button and play the corresponding sound if enabled
            checkAndPlaySound(updatePreferenceBtn, sounds.update);
            checkAndPlaySound(getPreferencesBtn, sounds.update);
            checkAndPlaySound(getRewardsBtn, sounds.update);
        }
    }
});

// Buttons to monitor
const updatePreferenceBtn = document.getElementById('updatePreferenceBtn');
const getPreferencesBtn = document.getElementById('getPreferencesBtn');
const getRewardsBtn = document.getElementById('getRewardsBtn');

// Observe the 'disabled' attribute of the buttons
[updatePreferenceBtn, getPreferencesBtn, getRewardsBtn].forEach(btn => {
    if (btn) {
        observer.observe(btn, { attributes: true });
    }
});

// Manual trigger function if needed for aggregation or submission count
function triggerUpdateSound() {
    playSound(sounds.update);
}

// Show popup message with sound
function showPopupAndSound(popupId) {
    const popup = document.getElementById(popupId);
    if (popup) {
        popup.style.display = 'block';
        popup.classList.remove('popup-msg'); // Restart animation
        void popup.offsetWidth; // Force reflow
        popup.classList.add('popup-msg');
        setTimeout(() => {
            popup.style.display = 'none';
        }, 2500);
    }
    triggerUpdateSound(); // Play the sound as well
}

// Call this after updating submission count
function onSubmissionCountUpdate() {
    showPopupAndSound('submissionPopup');
}

// Call this after updating aggregation count
function onAggregationCountUpdate() {
    showPopupAndSound('aggregationPopup');
}



document.addEventListener('DOMContentLoaded', function () {
    const form = document.getElementById('subscription-form');
    const submitButton = document.getElementById('submit-button');
    const beepSound = new Audio('assets_sounds/beep-6-96243.mp3'); // Path to sound file

    // Function to play sound when the button is clicked
    function playSound() {
        beepSound.play();
    }

    // Function to show popup message
    function showPopup(message) {
        alert(message);
    }

    form.addEventListener('submit', function (event) {
        event.preventDefault(); // Prevent the form from submitting immediately

        // Play the sound when the button is clicked
        playSound();

        // Get the email input value
        const email = document.getElementById('email').value.trim();

        // If email is not filled, show popup with error message
        if (!email) {
            showPopup("Please fill in the email address.");
        } else {
            // If the form is filled, simulate successful update (you can replace this with actual backend response logic)
            showPopup("Subscription Updated Successfully!");
            // Optionally, you can now submit the form programmatically if you want after the popup
            // form.submit();
        }
    });
});

// Disable button after pressing
function disableButtonAfterPress(buttonId) {
    document.getElementById(buttonId).disabled = true;
}

