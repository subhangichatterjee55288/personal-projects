document.addEventListener('DOMContentLoaded', () => {
    const signupForm = document.getElementById('signupForm');
    const loginForm = document.getElementById('loginForm');

    // Handle signup form submission
   /* if (signupForm) {
        signupForm.addEventListener('submit', async (event) => {
            event.preventDefault();

            const email = document.getElementById('email').value;
            const password = document.getElementById('password').value;
            const confirmPassword = document.getElementById('confirmPassword').value;

            if (password !== confirmPassword) {
                alert('Passwords do not match.');
                return;
            }

            try {
                const response = await fetch('/signup', {
                    method: 'POST',
                    headers: {
                        'Content-Type': 'application/json',
                    },
                    body: JSON.stringify({ email, password })
                });
                const data = await response.json();
                if (data.success) {
                    alert('Signup successful! Please login.');
                    window.location.href = 'index.html';
                } else {
                    alert(data.error || 'Signup failed.');
                }
            } catch (error) {
                console.error('Error during signup:', error);
                alert('An error occurred during signup.');
            }
        });
    }*/
    
    if (signupForm) {
        signupForm.addEventListener('submit', async (event) => {
            event.preventDefault();

            const email = document.getElementById('email').value;
            const password = document.getElementById('password').value;
            const confirmPassword = document.getElementById('confirmPassword').value;
            const recaptchaResponse = grecaptcha.getResponse();

            if (!recaptchaResponse) {
                alert('Please complete the CAPTCHA');
                return;
            }

            if (password !== confirmPassword) {
                alert('Passwords do not match.');
                return;
            }

           /* try {
                const response = await fetch('/signup', {
                    method: 'POST',
                    headers: {
                        'Content-Type': 'application/json',
                    },
                    body: JSON.stringify({ email, password, recaptchaResponse })
                });
                const data = await response.json();
                if (data.success) {
                    alert('Signup successful! Please login.');
                    window.location.href = '/login';
                } else {
                    alert(data.error || 'Signup failed.');
                    grecaptcha.reset(); // Reset CAPTCHA on failure
                }
            } catch (error) {
                console.error('Error during signup:', error);
                alert('An error occurred during signup.');
            } */
            try {
    const response = await fetch('/signup', {
        method: 'POST',
        headers: {
            'Content-Type': 'application/json',
        },
        body: JSON.stringify({ email, password, recaptchaResponse })
    });
    
    const data = await response.json();

    // Check if the response contains a message indicating success
    if (response.ok && data.message) {
        alert(data.message); // Show the success message from the server
        window.location.href = data.redirect_url; // Redirect the user to the email verification page
    } else {
        // If response.ok is false, it means an error occurred (such as 400 or 500)
        alert(data.error || 'Signup failed.');
        grecaptcha.reset(); // Reset CAPTCHA on failure
    }
} catch (error) {
    console.error('Error during signup:', error);
    alert('An error occurred during signup.');
}

        });
    }

    // Handle login form submission
   /* if (loginForm) {
        loginForm.addEventListener('submit', async (event) => {
            event.preventDefault();

            const email = document.getElementById('loginEmail').value;
            const password = document.getElementById('loginPassword').value;

            try {
                const response = await fetch('/login', {
                    method: 'POST',
                    headers: {
                        'Content-Type': 'application/json',
                    },
                    body: JSON.stringify({ email, password })
                });
                const data = await response.json();
                if (data.success) {
                    alert('Login successful!');
                    window.location.href = 'clientP.html';
                } else {
                    alert(data.error || 'Login failed.');
                }
            } catch (error) {
                console.error('Error during login:', error);
                alert('An error occurred during login.');
            }
        });
    }*/
    
     // Handle login form submission
    if (loginForm) {
        loginForm.addEventListener('submit', async (event) => {
            event.preventDefault();

            const email = document.getElementById('loginEmail').value;
            const password = document.getElementById('loginPassword').value;
            const recaptchaResponse = grecaptcha.getResponse();

            if (!recaptchaResponse) {
                alert('Please complete the CAPTCHA');
                return;
            }

            try {
                const response = await fetch('/login', {
                    method: 'POST',
                    headers: {
                        'Content-Type': 'application/json',
                    },
                    body: JSON.stringify({ email, password, recaptchaResponse })
                });
                const data = await response.json();
                if (data.success) {
                    alert('Login successful!');
                    window.location.href = 'clientP.html';
                } else {
                    grecaptcha.reset(); // Reset CAPTCHA on failure
                    alert(data.error || 'Login failed.');
                }
            } catch (error) {
                console.error('Error during login:', error);
                alert('An error occurred during login.');
            }
        });
    }
});

